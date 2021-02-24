(module
  (import "env" "add" (func $add (param i32 i32) (result i32)))
  (func (export "do_add") (result i32)
      (call $add (i32.const 1) (i32.const 2))
  )
)
