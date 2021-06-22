const {exec} = require('child_process');

function sh(cmd, ...params) {
  cmd = cmd + ' ' + params.join(' ');
  console.log(cmd)
  return new Promise((resolve, reject) => {
    exec(cmd, (error, stdout, stderr) => {
      if (error) return reject(error.message);
      if (stderr) return reject(stderr);
      resolve(stdout)
    });
  })
}

class Symbolizer {
  constructor() {
    this.nmExec = 'nm';
    this.objdumpExec = 'objdump';
  }

  middleware(config) {
    return async (ctx, next) => {
      if (ctx.path == '/v8/loadVMSymbols') {
        await this.parseVMSymbols(ctx)
      }
      await next()
    }
  }

  async parseVMSymbols(ctx) {
    const query = ctx.request.query;
    const result = {
      libName: query.libName,
      symbols: ['', ''],
      error: undefined,
      fileOffsetMinusVma: 0,
    };
    switch (query.platform) {
      case 'macos':
        await this.loadVMSymbolsMacOS(query, result);
        break;
      case 'linux':
        await this.loadVMSymbolsLinux(query, result);
        break;
      default:
        ctx.reponse.status = '404';
        return;
    }
    ctx.response.body = JSON.stringify(result);
  }

  async loadVMSymbolsMacOS(query, result) {
    let libName =
        (query.targetRootFS ? query.targetRootFS : '') + query.libName;
    try {
      result.symbols = [await sh(this.nmExec, '--demangle', '-n', libName), ''];
    } catch (e) {
      // If the library cannot be found on this system let's not panic.
      result.error = e.message;
    }
  }

  async loadVMSymbolsLinux(query, result) {
    let libName = query.libName;
    if (query.apkEmbeddedLibrary && libName.endsWith('.apk')) {
      libName = query.apkEmbeddedLibrary;
    }
    if (query.targetRootFS) {
      libName = libName.substring(libName.lastIndexOf('/') + 1);
      libName = query.targetRootFS + libName;
    }
    try {
      result.symbols = [
        await sh(this.nmExec, '-C', '-n', '-S', libName),
        await sh(this.nmExec, '-C', '-n', '-S', '-D', libName)
      ];

      const objdumpOutput = await sh(this.objdumpExec, '-h', libName);
      for (const line of objdumpOutput.split('\n')) {
        const [, sectionName, , vma, , fileOffset] = line.trim().split(/\s+/);
        if (sectionName === '.text') {
          result.fileOffsetMinusVma =
              parseInt(fileOffset, 16) - parseInt(vma, 16);
        }
      }
    } catch (e) {
      // If the library cannot be found on this system let's not panic.
      result.symbols = ['', ''];
    }
  }
}

module.exports = Symbolizer