
// Adjust chakra behavior for differential fuzzing.

this.WScript = new Proxy({}, {
  get(target, name) {
    switch (name) {
      case 'Echo':
        return __prettyPrintExtra;
      default:
        return {};
    }
  }
});
