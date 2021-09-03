while true 
do
  ./out/riscv64.debug/d8 --test ./test/mjsunit/mjsunit.js ./test/mjsunit/wasm/grow-shared-memory.js --random-seed=1083202268 --nohard-abort --testing-d8-test-runner --wasm-grow-shared-memory --experimental-wasm-threads
  if [ $? -ne 0 ]; then
	  break
  fi
done
