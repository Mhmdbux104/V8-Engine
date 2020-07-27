function debug(msg) {
  __prettyPrintExtra(msg);
}

function shouldBe(_a) {
  __prettyPrintExtra((typeof _a == "function" ? _a() : eval(_a)));
}
