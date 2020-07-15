load('//lib.star', 'waterfall_acls', 'tryserver_acls', 'v8_builder')
bk_defaults = {}
luci.bucket(name='ci', acls=waterfall_acls)
luci.bucket(name='try', acls=tryserver_acls)
luci.bucket(name='try.triggered', acls=tryserver_acls)
luci.bucket(name='ci.br.beta', acls=waterfall_acls)
luci.bucket(name='ci.br.stable', acls=waterfall_acls)
bk_defaults['ci'] = {
    'bucket':'ci',
    'executable':{'name':'v8', 'cipd_package':'infra/recipe_bundles/chromium.googlesource.com/chromium/tools/build', 'cipd_version':'refs/heads/master',},
    'swarming_tags':['vpython:native-python-wrapper'],
    'dimensions':{'host_class': 'default'},
    'service_account':'v8-ci-builder@chops-service-accounts.iam.gserviceaccount.com',
    'execution_timeout':7200,
    'build_numbers':True,
    'properties':{},
    
    
  }
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["V8 Linux"], 'mastername': 'client.v8', 'set_gclient_var': 'download_gcmole', 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'binary_size_tracking': {"category": "linux32", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - debug builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["V8 Linux - debug", "V8 Linux - gc stress"]},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - debug',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - shared',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'binary_size_tracking': {"category": "linux32", "binary": "libv8.so"}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - noi18n - debug',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - verify csa',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["V8 Linux64", "V8 Linux64 - fyi"], 'mastername': 'client.v8', 'track_build_dependencies': True, 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'binary_size_tracking': {"category": "linux64", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - debug builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'set_gclient_var': 'download_jsfunfuzz', 'triggers': ["V8 Fuzzer", "V8 Linux64 - debug", "V8 Linux64 - debug - fyi"]},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - custom snapshot - debug builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["V8 Linux64 - custom snapshot - debug", "V8 Linux64 GC Stress - custom snapshot"]},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - internal snapshot',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - debug',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - custom snapshot - debug',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - debug - header includes',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'set_gclient_var': 'check_v8_header_includes'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - shared',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - verify csa',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Fuchsia - builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'target_platform': 'fuchsia', 'mastername': 'client.v8', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["V8 Fuchsia"]},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Fuchsia - debug builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', 'target_platform': 'fuchsia', 'mastername': 'client.v8', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Presubmit',
    bucket='ci',
    executable={'name':'v8/presubmit',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Win32 - builder',
    bucket='ci',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'triggers': ["V8 Win32"], '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'binary_size_tracking': {"category": "win32", "binary": "d8.exe"}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Win32 - debug builder',
    bucket='ci',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["V8 Win32 - debug"]},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Win32',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Win32 - debug',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Win64',
    bucket='ci',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'binary_size_tracking': {"category": "win64", "binary": "d8.exe"}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Win64 - debug',
    bucket='ci',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Win64 - msvc',
    bucket='ci',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'use_goma': False, '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Mac64',
    bucket='ci',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'binary_size_tracking': {"category": "mac64", "binary": "d8"}},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Mac64 - debug',
    bucket='ci',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - gc stress',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 GC Stress - custom snapshot',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Mac64 GC Stress',
    bucket='ci',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 ASAN',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 TSAN - builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["V8 Linux64 TSAN", "V8 Linux64 TSAN - concurrent marking", "V8 Linux64 TSAN - isolates"]},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 TSAN',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 TSAN - concurrent marking',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 TSAN - isolates',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - arm64 - sim - CFI',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - arm64 - sim - MSAN',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'set_gclient_var': 'checkout_instrumented_libraries'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Mac64 ASAN',
    bucket='ci',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Win64 ASAN',
    bucket='ci',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Fuzzer',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux gcc',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'use_goma': False, 'mastername': 'client.v8', 'set_gclient_var': 'check_v8_header_includes'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 gcc - debug',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', 'use_goma': False, 'mastername': 'client.v8', 'set_gclient_var': 'check_v8_header_includes'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - cfi',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 UBSan',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - pointer compression',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - pointer compression without dchecks',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers_proxy': True, 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - arm64 - sim - pointer compression - builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["V8 Linux64 - arm64 - sim - pointer compression"]},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - arm64 - sim - pointer compression',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - vtunejit',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'set_gclient_var': 'checkout_ittapi'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - full debug',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Arm - builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["V8 Arm"], 'mastername': 'client.v8.ports', 'target_arch': 'arm', 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'binary_size_tracking': {"category": "linux_arm32", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Arm - debug builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', 'triggers': ["V8 Arm - debug", "V8 Arm GC Stress"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'target_arch': 'arm', 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Android Arm - builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports', 'target_arch': 'arm', 'build_config': 'Release', 'target_platform': 'android', 'binary_size_tracking': {"category": "android_arm32", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - arm - sim',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - arm - sim - debug',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - arm - sim - lite',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - arm - sim - lite - debug',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Arm',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=28800,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Arm - debug',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=27000,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Arm GC Stress',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=30600,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Arm64 - builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'target_arch': 'arm', 'target_bits': 64, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Android Arm64 - builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["V8 Android Arm64 - N5X"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports', 'target_arch': 'arm', 'build_config': 'Release', 'target_platform': 'android', 'binary_size_tracking': {"category": "android_arm64", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Android Arm64 - debug builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', 'target_platform': 'android', 'target_arch': 'arm', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Android Arm64 - N5X',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - arm64 - sim',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - arm64 - sim - debug',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - arm64 - sim - gc stress',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=23400,
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - mipsel - sim - builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports', 'triggers': ["V8 Linux - mipsel - sim"]},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - mips64el - sim - builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports', 'triggers': ["V8 Linux - mips64el - sim"]},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - mipsel - sim',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - mips64el - sim',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - ppc64 - sim',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=19800,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - s390x - sim',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=19800,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 iOS - sim',
    bucket='ci',
    dimensions={'os': 'Mac-10.14', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$depot_tools/osx_sdk': {'sdk_version': '11b52'}, 'target_platform': 'ios', 'mastername': 'client.v8', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - debug - perfetto - builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["V8 Linux64 - debug - perfetto"]},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - debug - perfetto',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - fyi',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - debug - fyi',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - gcov coverage',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'use_goma': False, 'enable_swarming': False, 'mastername': 'client.v8', 'clobber': True, 'coverage': 'gcov', 'build_config': 'Release'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - predictable',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Fuchsia',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Mac64 - full debug',
    bucket='ci',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Blink Mac',
    bucket='ci',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    execution_timeout=10800,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Blink Win',
    bucket='ci',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    execution_timeout=10800,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Blink Linux',
    bucket='ci',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Blink Linux Debug',
    bucket='ci',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Blink Linux Future',
    bucket='ci',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci'], 
    name='Linux Debug Builder',
    bucket='ci',
    executable={'name':'chromium',  },
    dimensions={'host_class': 'large_disk', 'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi', 'triggers': ["cr_linux_dbg"]},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux GN',
    bucket='ci',
    executable={'name':'chromium',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Android GN (dbg)',
    bucket='ci',
    executable={'name':'chromium',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci'], 
    name='Linux ASAN Builder',
    bucket='ci',
    executable={'name':'chromium',  },
    dimensions={'host_class': 'large_disk', 'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=18000,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci'], 
    name='Linux Tests (dbg)(1)',
    bucket='ci',
    executable={'name':'chromium',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci'], 
    name='Win V8 FYI Release (NVIDIA)',
    bucket='ci',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    execution_timeout=10800,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci'], 
    name='Mac V8 FYI Release (Intel)',
    bucket='ci',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='Linux V8 FYI Release (NVIDIA)',
    bucket='ci',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci'], 
    name='Linux V8 FYI Release - pointer compression (NVIDIA)',
    bucket='ci',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci'], 
    name='Android V8 FYI Release (Nexus 5X)',
    bucket='ci',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=10800,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - node.js integration ng',
    bucket='ci',
    executable={'name':'v8/node_integration_ng',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'v8_tot': True, 'mastername': 'client.v8.fyi', 'triggers': ["v8_node_linux64_perf"]},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Win64 ASAN - release builder',
    bucket='ci',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8.clusterfuzz', 'clobber': True, 'clusterfuzz_archive': {"bitness": "64", "bucket": "v8-asan", "name": "d8-asan"}, 'build_config': 'Release', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Win64 ASAN - debug builder',
    bucket='ci',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8.clusterfuzz', 'clobber': True, 'clusterfuzz_archive': {"bitness": "64", "bucket": "v8-asan", "name": "d8-asan"}, 'build_config': 'Debug', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Mac64 ASAN - release builder',
    bucket='ci',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8.clusterfuzz', 'clobber': True, 'clusterfuzz_archive': {"bucket": "v8-asan", "name": "d8-asan"}, 'build_config': 'Release', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Mac64 ASAN - debug builder',
    bucket='ci',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8.clusterfuzz', 'clobber': True, 'clusterfuzz_archive': {"bucket": "v8-asan", "name": "d8-asan"}, 'build_config': 'Debug', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Linux64 - release builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["V8 NumFuzz"], 'mastername': 'client.v8.clusterfuzz', 'clusterfuzz_archive': {"bucket": "v8-asan", "name": "d8"}, 'build_config': 'Release', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Linux64 - debug builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["V8 NumFuzz - debug"], 'mastername': 'client.v8.clusterfuzz', 'clusterfuzz_archive': {"bucket": "v8-asan", "name": "d8"}, 'build_config': 'Debug', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Linux64 ASAN no inline - release builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8.clusterfuzz', 'clobber': True, 'clusterfuzz_archive': {"bucket": "v8-asan", "name": "d8-asan-no-inline"}, 'build_config': 'Release', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Linux64 ASAN - debug builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8.clusterfuzz', 'clobber': True, 'clusterfuzz_archive': {"bucket": "v8-asan", "name": "d8-asan"}, 'build_config': 'Debug', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Linux64 ASAN arm64 - debug builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8.clusterfuzz', 'clobber': True, 'clusterfuzz_archive': {"bucket": "v8-asan", "name": "d8-arm64-asan"}, 'build_config': 'Debug', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Linux ASAN arm - debug builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8.clusterfuzz', 'clobber': True, 'clusterfuzz_archive': {"bucket": "v8-asan", "name": "d8-arm-asan"}, 'build_config': 'Debug', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Linux MSAN no origins',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8.clusterfuzz', 'clobber': True, 'set_gclient_var': 'checkout_instrumented_libraries', 'build_config': 'Release', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'clusterfuzz_archive': {"bucket": "v8-msan", "name": "d8-msan-no-origins"}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Linux MSAN chained origins',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8.clusterfuzz', 'clobber': True, 'set_gclient_var': 'checkout_instrumented_libraries', 'build_config': 'Release', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'clusterfuzz_archive': {"bucket": "v8-msan", "name": "d8-msan-chained-origins"}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Linux64 CFI - release builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8.clusterfuzz', 'clobber': True, 'clusterfuzz_archive': {"bucket": "v8-cfi", "name": "d8-cfi"}, 'build_config': 'Release', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Linux64 TSAN - release builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.clusterfuzz', 'triggers': ["V8 NumFuzz - TSAN"]},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Clusterfuzz Linux64 UBSan - release builder',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8.clusterfuzz', 'clobber': True, 'clusterfuzz_archive': {"bucket": "v8-ubsan", "name": "d8-ubsan"}, 'build_config': 'Release', 'default_targets': ["v8_clusterfuzz"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 NumFuzz',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8.clusterfuzz'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 NumFuzz - debug',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8.clusterfuzz'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 NumFuzz - TSAN',
    bucket='ci',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8.clusterfuzz'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='Linux - Future',
    bucket='ci',
    executable={'name':'chromium',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.chromium'},
  )
v8_builder( bk_defaults['ci'], 
    name='Linux - Future (dbg)',
    bucket='ci',
    executable={'name':'chromium',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.chromium'},
  )
v8_builder( bk_defaults['ci'], 
    name='Linux V8 API Stability',
    bucket='ci',
    executable={'name':'chromium',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.chromium'},
  )
v8_builder( bk_defaults['ci'], 
    name='Auto-tag',
    bucket='ci',
    executable={'name':'v8/auto_tag',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    service_account='v8-ci-autoroll-builder@chops-service-accounts.iam.gserviceaccount.com',
    execution_timeout=21600,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.branches'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Arm32',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 32, 'target_arch': 'arm'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Arm64',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 64, 'target_arch': 'arm'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Android Arm32',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 32, 'build_config': 'Release', 'target_platform': 'android', 'target_arch': 'arm'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Android Arm64',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 64, 'build_config': 'Release', 'target_platform': 'android', 'target_arch': 'arm'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Linux32',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 32},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Linux32 Debug',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 32},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Linux64',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 64},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Linux64 Debug',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 64},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Win32',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 32},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Win32 Debug',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 32},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Win64',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 64},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Win64 Debug',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 64},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Mac64',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 64},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Official Mac64 Debug',
    bucket='ci',
    executable={'name':'v8/archive',  },
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.official', 'target_bits': 64},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci'], 
    name='V8 lkgr finder',
    bucket='ci',
    executable={'name':'lkgr_finder', 'cipd_package':'infra/recipe_bundles/chromium.googlesource.com/infra/infra', 'cipd_version':'refs/heads/master',},
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    service_account='v8-ci-autoroll-builder@chops-service-accounts.iam.gserviceaccount.com',
    properties={'lkgr_project': 'v8', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'allowed_lag': 4},
  )
v8_builder( bk_defaults['ci'], 
    name='Auto-roll - push',
    bucket='ci',
    executable={'name':'v8/auto_roll_push',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    service_account='v8-ci-autoroll-builder@chops-service-accounts.iam.gserviceaccount.com',
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='Auto-roll - deps',
    bucket='ci',
    executable={'name':'v8/auto_roll_deps',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    service_account='v8-ci-autoroll-builder@chops-service-accounts.iam.gserviceaccount.com',
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='Auto-roll - v8 deps',
    bucket='ci',
    executable={'name':'v8/auto_roll_v8_deps',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    service_account='v8-ci-autoroll-builder@chops-service-accounts.iam.gserviceaccount.com',
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='Auto-roll - test262',
    bucket='ci',
    executable={'name':'v8/auto_roll_v8_deps',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    service_account='v8-ci-autoroll-builder@chops-service-accounts.iam.gserviceaccount.com',
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='Auto-roll - wasm-spec',
    bucket='ci',
    executable={'name':'v8/auto_roll_v8_deps',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    service_account='v8-ci-autoroll-builder@chops-service-accounts.iam.gserviceaccount.com',
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='Auto-roll - release process',
    bucket='ci',
    executable={'name':'v8/auto_roll_release_process',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    service_account='v8-ci-autoroll-builder@chops-service-accounts.iam.gserviceaccount.com',
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Arm - builder - perf',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers_proxy': True, 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'target_arch': 'arm', 'mastername': 'client.v8.perf'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Arm64 - builder - perf',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers_proxy': True, 'mastername': 'client.v8.perf', 'target_arch': 'arm', 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'target_bits': 64},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Android Arm - builder - perf',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers_proxy': True, '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.perf', 'target_arch': 'arm', 'build_config': 'Release', 'target_platform': 'android'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Android Arm64 - builder - perf',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers_proxy': True, '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.perf', 'target_arch': 'arm', 'build_config': 'Release', 'target_platform': 'android'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux - builder - perf',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers_proxy': True, 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.perf'},
  )
v8_builder( bk_defaults['ci'], 
    name='V8 Linux64 - builder - perf',
    bucket='ci',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers_proxy': True, 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.perf'},
  )
bk_defaults['try'] = {
    'bucket':'try',
    'executable':{'name':'v8', 'cipd_package':'infra/recipe_bundles/chromium.googlesource.com/chromium/tools/build', 'cipd_version':'refs/heads/master',},
    'swarming_tags':['vpython:native-python-wrapper'],
    'dimensions':{'host_class': 'default'},
    'service_account':'v8-try-builder@chops-service-accounts.iam.gserviceaccount.com',
    'execution_timeout':1800,
    
    'properties':{'mastername': 'tryserver.v8'},
    
    
  }
v8_builder( bk_defaults['try'], 
    name='v8_ios_simulator',
    bucket='try',
    dimensions={'os': 'Mac-10.13'},
    properties={'build_config': 'Release', '$depot_tools/osx_sdk': {'sdk_version': '11b52'}, 'target_platform': 'ios', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_gc_stress_dbg_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=3600,
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux_gc_stress_dbg_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_gcc_compile_rel',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=2700,
    properties={'build_config': 'Release', 'default_targets': ["d8"], 'use_goma': False, 'set_gclient_var': 'check_v8_header_includes'},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_gcc_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=2700,
    properties={'build_config': 'Release', 'use_goma': False, 'set_gclient_var': 'check_v8_header_includes', 'triggers': ["v8_linux_gcc_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_shared_compile_rel',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_gcc_compile_dbg',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=2700,
    properties={'build_config': 'Debug', 'default_targets': ["d8"], 'use_goma': False, 'set_gclient_var': 'check_v8_header_includes'},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_header_includes_dbg',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'set_gclient_var': 'check_v8_header_includes'},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_msan_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=3600,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'set_gclient_var': 'checkout_instrumented_libraries', 'triggers': ["v8_linux64_msan_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_tsan_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=3600,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_tsan_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_arm_dbg_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=3600,
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux_arm_dbg_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_arm64_dbg_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=3600,
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux_arm64_dbg_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_arm64_gc_stress_dbg_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=3600,
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux_arm64_gc_stress_dbg_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_mipsel_compile_rel',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_mips64el_compile_rel',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_android_arm_compile_rel',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'target_platform': 'android', 'target_arch': 'arm', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_android_arm64_compile_dbg',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', 'target_platform': 'android', 'target_arch': 'arm', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_mac64_asan_rel_ng',
    bucket='try',
    dimensions={'os': 'Mac-10.13'},
    execution_timeout=3600,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_mac64_asan_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_mac64_gc_stress_dbg_ng',
    bucket='try',
    dimensions={'os': 'Mac-10.13'},
    execution_timeout=3600,
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_mac64_gc_stress_dbg_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_presubmit',
    bucket='try',
    executable={'name':'run_presubmit',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=600,
    properties={'runhooks': True, 'repo_name': 'v8'},
    priority=25,
  )
v8_builder( bk_defaults['try'], 
    name='v8_win_compile_dbg',
    bucket='try',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_win_dbg_ng',
    bucket='try',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    execution_timeout=3600,
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'triggers': ["v8_win_dbg_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_win64_dbg_ng',
    bucket='try',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    execution_timeout=3600,
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'triggers': ["v8_win64_dbg_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_win64_msvc_compile_rel',
    bucket='try',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    execution_timeout=3600,
    properties={'build_config': 'Release', 'use_goma': False, '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_chromium_gn_rel',
    bucket='try',
    executable={'name':'chromium_trybot',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=3600,
    build_numbers=True,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_blink_rel',
    bucket='try',
    executable={'name':'chromium_trybot',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=4400,
    build_numbers=True,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_android_arm64_n5x_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'target_platform': 'android', 'target_arch': 'arm', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_android_arm64_n5x_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_fuchsia_compile_rel',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'target_platform': 'fuchsia', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_fuchsia_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'target_platform': 'fuchsia', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_fuchsia_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_arm64_pointer_compression_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_arm64_pointer_compression_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_asan_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_asan_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_cfi_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_cfi_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_dbg_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_dbg_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_gc_stress_custom_snapshot_dbg_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_gc_stress_custom_snapshot_dbg_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_fyi_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_fyi_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_nodcheck_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_nodcheck_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_perfetto_dbg_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_perfetto_dbg_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_pointer_compression_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_pointer_compression_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_tsan_isolates_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_tsan_isolates_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_ubsan_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_ubsan_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_shared_compile_rel',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux64_verify_csa_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux64_verify_csa_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_arm64_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux_arm64_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_arm64_cfi_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux_arm64_cfi_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_arm_lite_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux_arm_lite_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_arm_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=2400,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux_arm_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_dbg_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux_dbg_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_nodcheck_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=2400,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux_nodcheck_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_noi18n_compile_dbg',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_noi18n_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=3600,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux_noi18n_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=2400,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'set_gclient_var': 'download_gcmole', 'triggers': ["v8_linux_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_optional_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux_optional_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_verify_csa_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=2400,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_linux_verify_csa_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_mac64_rel_ng',
    bucket='try',
    dimensions={'os': 'Mac-10.13'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_mac64_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_mac64_dbg_ng',
    bucket='try',
    dimensions={'os': 'Mac-10.13'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'triggers': ["v8_mac64_dbg_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_mac64_compile_full_dbg_ng',
    bucket='try',
    dimensions={'os': 'Mac-10.13'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_odroid_arm_rel_ng',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'target_arch': 'arm', 'triggers': ["v8_odroid_arm_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_linux_torque_compare',
    bucket='try',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'default_targets': ["compare_torque_runs"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['try'], 
    name='v8_win64_asan_rel_ng',
    bucket='try',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    execution_timeout=3600,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'triggers': ["v8_win64_asan_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_win64_msvc_rel_ng',
    bucket='try',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    execution_timeout=3600,
    properties={'build_config': 'Release', 'use_goma': False, '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'triggers': ["v8_win64_msvc_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_win64_rel_ng',
    bucket='try',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'triggers': ["v8_win64_rel_ng_triggered"]},
  )
v8_builder( bk_defaults['try'], 
    name='v8_win_rel_ng',
    bucket='try',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'triggers': ["v8_win_rel_ng_triggered"]},
  )
bk_defaults['try.triggered'] = {
    'bucket':'try.triggered',
    'executable':{'name':'v8', 'cipd_package':'infra/recipe_bundles/chromium.googlesource.com/chromium/tools/build', 'cipd_version':'refs/heads/master',},
    'swarming_tags':['vpython:native-python-wrapper'],
    'dimensions':{'host_class': 'multibot', 'pool': 'luci.v8.try'},
    'service_account':'v8-try-builder@chops-service-accounts.iam.gserviceaccount.com',
    'execution_timeout':3600,
    
    'properties':{'mastername': 'tryserver.v8'},
    'caches':[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
    
  }
v8_builder( bk_defaults['try.triggered'], 
    name='v8_android_arm64_n5x_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_fuchsia_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_arm64_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_arm64_cfi_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_arm_dbg_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_arm64_dbg_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_arm64_gc_stress_dbg_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_arm_lite_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_arm_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_dbg_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_gc_stress_dbg_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_gcc_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_nodcheck_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_noi18n_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_optional_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux_verify_csa_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_arm64_pointer_compression_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_asan_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_cfi_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_dbg_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_fyi_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_gc_stress_custom_snapshot_dbg_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_msan_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_nodcheck_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_perfetto_dbg_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_pointer_compression_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_tsan_isolates_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_tsan_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_ubsan_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_linux64_verify_csa_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_mac64_asan_rel_ng_triggered',
    bucket='try.triggered',
    execution_timeout=7200,
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_mac64_gc_stress_dbg_ng_triggered',
    bucket='try.triggered',
    execution_timeout=7200,
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_mac64_rel_ng_triggered',
    bucket='try.triggered',
    execution_timeout=7200,
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_mac64_dbg_ng_triggered',
    bucket='try.triggered',
    execution_timeout=7200,
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_odroid_arm_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_win64_asan_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_win_dbg_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_win64_dbg_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_win64_msvc_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_win64_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_win_rel_ng_triggered',
    bucket='try.triggered',
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_flako',
    bucket='try.triggered',
    executable={'name':'v8/flako',  },
    execution_timeout=14400,
  )
v8_builder( bk_defaults['try.triggered'], 
    name='v8_verify_flakes',
    bucket='try.triggered',
    executable={'name':'v8/verify_flakes',  },
    execution_timeout=16200,
  )
bk_defaults['ci.br.beta'] = {
    'bucket':'ci.br.beta',
    'executable':{'name':'v8', 'cipd_package':'infra/recipe_bundles/chromium.googlesource.com/chromium/tools/build', 'cipd_version':'refs/heads/master',},
    'swarming_tags':['vpython:native-python-wrapper'],
    'dimensions':{'host_class': 'default', 'pool': 'luci.v8.ci'},
    'service_account':'v8-ci-builder@chops-service-accounts.iam.gserviceaccount.com',
    'execution_timeout':7200,
    'build_numbers':True,
    'properties':{},
    
    
  }
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["BETA V8 Linux"], 'mastername': 'client.v8', 'set_gclient_var': 'download_gcmole', 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'binary_size_tracking': {"category": "linux32", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - debug builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["BETA V8 Linux - debug", "BETA V8 Linux - gc stress"]},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - debug',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - shared',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'binary_size_tracking': {"category": "linux32", "binary": "libv8.so"}},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - noi18n - debug',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - verify csa',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["BETA V8 Linux64"], 'mastername': 'client.v8', 'track_build_dependencies': True, 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'binary_size_tracking': {"category": "linux64", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - debug builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'set_gclient_var': 'download_jsfunfuzz', 'triggers': ["BETA V8 Fuzzer", "BETA V8 Linux64 - debug"]},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - custom snapshot - debug builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["BETA V8 Linux64 - custom snapshot - debug", "BETA V8 Linux64 GC Stress - custom snapshot"]},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - internal snapshot',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - debug',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - custom snapshot - debug',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - debug - header includes',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'set_gclient_var': 'check_v8_header_includes'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - shared',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - verify csa',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Fuchsia - builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'target_platform': 'fuchsia', 'mastername': 'client.v8', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Fuchsia - debug builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', 'target_platform': 'fuchsia', 'mastername': 'client.v8', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Presubmit',
    bucket='ci.br.beta',
    executable={'name':'v8/presubmit',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Win32 - builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'triggers': ["BETA V8 Win32"], '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'binary_size_tracking': {"category": "win32", "binary": "d8.exe"}},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Win32 - debug builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["BETA V8 Win32 - debug"]},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Win32',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Win32 - debug',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Win64',
    bucket='ci.br.beta',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'binary_size_tracking': {"category": "win64", "binary": "d8.exe"}},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Win64 - debug',
    bucket='ci.br.beta',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Win64 - msvc',
    bucket='ci.br.beta',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'use_goma': False, '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Mac64',
    bucket='ci.br.beta',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'binary_size_tracking': {"category": "mac64", "binary": "d8"}},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Mac64 - debug',
    bucket='ci.br.beta',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 iOS - sim',
    bucket='ci.br.beta',
    dimensions={'os': 'Mac-10.14', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$depot_tools/osx_sdk': {'sdk_version': '11b52'}, 'target_platform': 'ios', 'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - gc stress',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 GC Stress - custom snapshot',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Mac64 GC Stress',
    bucket='ci.br.beta',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 ASAN',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 TSAN - builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["BETA V8 Linux64 TSAN", "BETA V8 Linux64 TSAN - concurrent marking", "BETA V8 Linux64 TSAN - isolates"]},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 TSAN',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 TSAN - concurrent marking',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 TSAN - isolates',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - arm64 - sim - CFI',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - arm64 - sim - MSAN',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'set_gclient_var': 'checkout_instrumented_libraries'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Mac64 ASAN',
    bucket='ci.br.beta',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Win64 ASAN',
    bucket='ci.br.beta',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Fuzzer',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux gcc',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'use_goma': False, 'mastername': 'client.v8', 'set_gclient_var': 'check_v8_header_includes'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 gcc - debug',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', 'use_goma': False, 'mastername': 'client.v8', 'set_gclient_var': 'check_v8_header_includes'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - cfi',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 UBSan',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - pointer compression',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - pointer compression without dchecks',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers_proxy': True, 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - arm64 - sim - pointer compression - builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["BETA V8 Linux64 - arm64 - sim - pointer compression"]},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux64 - arm64 - sim - pointer compression',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - vtunejit',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'set_gclient_var': 'checkout_ittapi'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - full debug',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Blink Mac',
    bucket='ci.br.beta',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    execution_timeout=10800,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Blink Win',
    bucket='ci.br.beta',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    execution_timeout=10800,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Blink Linux',
    bucket='ci.br.beta',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Blink Linux Debug',
    bucket='ci.br.beta',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Blink Linux Future',
    bucket='ci.br.beta',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='Linux Debug Builder',
    bucket='ci.br.beta',
    executable={'name':'chromium',  },
    dimensions={'host_class': 'large_disk', 'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi', 'triggers': ["cr_linux_dbg"]},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux GN',
    bucket='ci.br.beta',
    executable={'name':'chromium',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Android GN (dbg)',
    bucket='ci.br.beta',
    executable={'name':'chromium',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='Linux ASAN Builder',
    bucket='ci.br.beta',
    executable={'name':'chromium',  },
    dimensions={'host_class': 'large_disk', 'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=18000,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='Linux Tests (dbg)(1)',
    bucket='ci.br.beta',
    executable={'name':'chromium',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Arm - builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["BETA V8 Arm"], 'mastername': 'client.v8.ports', 'target_arch': 'arm', 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'binary_size_tracking': {"category": "linux_arm32", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Arm - debug builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', 'triggers': ["BETA V8 Arm - debug", "BETA V8 Arm GC Stress"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'target_arch': 'arm', 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Android Arm - builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports', 'target_arch': 'arm', 'build_config': 'Release', 'target_platform': 'android', 'binary_size_tracking': {"category": "android_arm32", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - arm - sim',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - arm - sim - debug',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - arm - sim - lite',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - arm - sim - lite - debug',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Arm',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    execution_timeout=28800,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Arm - debug',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    execution_timeout=27000,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Arm GC Stress',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    execution_timeout=30600,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Arm64 - builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'target_arch': 'arm', 'target_bits': 64, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Android Arm64 - builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["BETA V8 Android Arm64 - N5X"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports', 'target_arch': 'arm', 'build_config': 'Release', 'target_platform': 'android', 'binary_size_tracking': {"category": "android_arm64", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Android Arm64 - debug builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', 'target_platform': 'android', 'target_arch': 'arm', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Android Arm64 - N5X',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - arm64 - sim',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - arm64 - sim - debug',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - arm64 - sim - gc stress',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=23400,
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - mipsel - sim - builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports', 'triggers': ["BETA V8 Linux - mipsel - sim"]},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - mips64el - sim - builder',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports', 'triggers': ["BETA V8 Linux - mips64el - sim"]},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - mipsel - sim',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - mips64el - sim',
    bucket='ci.br.beta',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - ppc64 - sim',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=19800,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.beta'], 
    name='V8 Linux - s390x - sim',
    bucket='ci.br.beta',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=19800,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
bk_defaults['ci.br.stable'] = {
    'bucket':'ci.br.stable',
    'executable':{'name':'v8', 'cipd_package':'infra/recipe_bundles/chromium.googlesource.com/chromium/tools/build', 'cipd_version':'refs/heads/master',},
    'swarming_tags':['vpython:native-python-wrapper'],
    'dimensions':{'host_class': 'default', 'pool': 'luci.v8.ci'},
    'service_account':'v8-ci-builder@chops-service-accounts.iam.gserviceaccount.com',
    'execution_timeout':7200,
    'build_numbers':True,
    'properties':{},
    
    
  }
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["STABLE V8 Linux"], 'mastername': 'client.v8', 'set_gclient_var': 'download_gcmole', 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'binary_size_tracking': {"category": "linux32", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - debug builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["STABLE V8 Linux - debug", "STABLE V8 Linux - gc stress"]},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - debug',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - shared',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'binary_size_tracking': {"category": "linux32", "binary": "libv8.so"}},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - noi18n - debug',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - verify csa',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["STABLE V8 Linux64"], 'mastername': 'client.v8', 'track_build_dependencies': True, 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'binary_size_tracking': {"category": "linux64", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - debug builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'set_gclient_var': 'download_jsfunfuzz', 'triggers': ["STABLE V8 Fuzzer", "STABLE V8 Linux64 - debug"]},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - custom snapshot - debug builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["STABLE V8 Linux64 - custom snapshot - debug", "STABLE V8 Linux64 GC Stress - custom snapshot"]},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - internal snapshot',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - debug',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - custom snapshot - debug',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - debug - header includes',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'set_gclient_var': 'check_v8_header_includes'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - shared',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - verify csa',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Fuchsia - builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'target_platform': 'fuchsia', 'mastername': 'client.v8', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Fuchsia - debug builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', 'target_platform': 'fuchsia', 'mastername': 'client.v8', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Presubmit',
    bucket='ci.br.stable',
    executable={'name':'v8/presubmit',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Win32 - builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'triggers': ["STABLE V8 Win32"], '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'binary_size_tracking': {"category": "win32", "binary": "d8.exe"}},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Win32 - debug builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["STABLE V8 Win32 - debug"]},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Win32',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Win32 - debug',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Win64',
    bucket='ci.br.stable',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'binary_size_tracking': {"category": "win64", "binary": "d8.exe"}},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Win64 - debug',
    bucket='ci.br.stable',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Win64 - msvc',
    bucket='ci.br.stable',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'use_goma': False, '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Mac64',
    bucket='ci.br.stable',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'binary_size_tracking': {"category": "mac64", "binary": "d8"}},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Mac64 - debug',
    bucket='ci.br.stable',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - gc stress',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 GC Stress - custom snapshot',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Mac64 GC Stress',
    bucket='ci.br.stable',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 ASAN',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 TSAN - builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["STABLE V8 Linux64 TSAN", "STABLE V8 Linux64 TSAN - concurrent marking", "STABLE V8 Linux64 TSAN - isolates"]},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 TSAN',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 TSAN - concurrent marking',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 TSAN - isolates',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - arm64 - sim - CFI',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - arm64 - sim - MSAN',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'set_gclient_var': 'checkout_instrumented_libraries'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Mac64 ASAN',
    bucket='ci.br.stable',
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Win64 ASAN',
    bucket='ci.br.stable',
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Fuzzer',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux gcc',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', 'use_goma': False, 'mastername': 'client.v8', 'set_gclient_var': 'check_v8_header_includes'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 gcc - debug',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', 'use_goma': False, 'mastername': 'client.v8', 'set_gclient_var': 'check_v8_header_includes'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - cfi',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 UBSan',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - pointer compression',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - pointer compression without dchecks',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers_proxy': True, 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - arm64 - sim - pointer compression - builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'triggers': ["STABLE V8 Linux64 - arm64 - sim - pointer compression"]},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux64 - arm64 - sim - pointer compression',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - vtunejit',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8', 'set_gclient_var': 'checkout_ittapi'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - full debug',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Blink Mac',
    bucket='ci.br.stable',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Mac-10.13', 'cpu': 'x86-64'},
    execution_timeout=10800,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
    caches=[
      swarming.cache(
          path='osx_sdk',
          name='osx_sdk',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Blink Win',
    bucket='ci.br.stable',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Windows-10', 'cpu': 'x86-64'},
    execution_timeout=10800,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'enable_ats': True, 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Blink Linux',
    bucket='ci.br.stable',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Blink Linux Debug',
    bucket='ci.br.stable',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Blink Linux Future',
    bucket='ci.br.stable',
    executable={'name':'chromium_integration',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='Linux Debug Builder',
    bucket='ci.br.stable',
    executable={'name':'chromium',  },
    dimensions={'host_class': 'large_disk', 'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi', 'triggers': ["cr_linux_dbg"]},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux GN',
    bucket='ci.br.stable',
    executable={'name':'chromium',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Android GN (dbg)',
    bucket='ci.br.stable',
    executable={'name':'chromium',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='Linux ASAN Builder',
    bucket='ci.br.stable',
    executable={'name':'chromium',  },
    dimensions={'host_class': 'large_disk', 'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=18000,
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='Linux Tests (dbg)(1)',
    bucket='ci.br.stable',
    executable={'name':'chromium',  },
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.fyi'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Arm - builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["STABLE V8 Arm"], 'mastername': 'client.v8.ports', 'target_arch': 'arm', 'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'binary_size_tracking': {"category": "linux_arm32", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Arm - debug builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', 'triggers': ["STABLE V8 Arm - debug", "STABLE V8 Arm GC Stress"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'target_arch': 'arm', 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Android Arm - builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports', 'target_arch': 'arm', 'build_config': 'Release', 'target_platform': 'android', 'binary_size_tracking': {"category": "android_arm32", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - arm - sim',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - arm - sim - debug',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - arm - sim - lite',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - arm - sim - lite - debug',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Arm',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    execution_timeout=28800,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Arm - debug',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    execution_timeout=27000,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Arm GC Stress',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    execution_timeout=30600,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Arm64 - builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'target_arch': 'arm', 'target_bits': 64, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Android Arm64 - builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'triggers': ["STABLE V8 Android Arm64 - N5X"], '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports', 'target_arch': 'arm', 'build_config': 'Release', 'target_platform': 'android', 'binary_size_tracking': {"category": "android_arm64", "binary": "d8"}},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Android Arm64 - debug builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', 'target_platform': 'android', 'target_arch': 'arm', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Android Arm64 - N5X',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - arm64 - sim',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - arm64 - sim - debug',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - arm64 - sim - gc stress',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=23400,
    properties={'build_config': 'Debug', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - mipsel - sim - builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports', 'triggers': ["STABLE V8 Linux - mipsel - sim"]},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - mips64el - sim - builder',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports', 'triggers': ["STABLE V8 Linux - mips64el - sim"]},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - mipsel - sim',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - mips64el - sim',
    bucket='ci.br.stable',
    dimensions={'host_class': 'multibot'},
    execution_timeout=19800,
    properties={'mastername': 'client.v8.ports'},
    caches=[
      swarming.cache(
          path='builder',
          name='v8_builder_cache_nowait',
          )
    ],
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - ppc64 - sim',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=19800,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )
v8_builder( bk_defaults['ci.br.stable'], 
    name='V8 Linux - s390x - sim',
    bucket='ci.br.stable',
    dimensions={'os': 'Ubuntu-16.04', 'cpu': 'x86-64'},
    execution_timeout=19800,
    properties={'build_config': 'Release', '$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}, 'mastername': 'client.v8.ports'},
  )