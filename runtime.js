function BenchEmptyCalls() {
	for (var i=0; i<100000000; i++) {
		%EmptyCall();
	}
}

BenchEmptyCalls();
