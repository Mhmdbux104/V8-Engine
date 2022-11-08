;; expected = R"---(;; This is a polyglot C++/WAT file.
;; Comment lines are ignored and not expected in the disassembler output.
(module
  ;; Structs.
  (type $type0 (struct))
  (type $type1 (struct (field $field0 i32)))
  (type $type2 (struct (field $field0 (mut i32)) (field $field1 (mut i64))))
  (type $type3 (struct (field $field0 i8) (field $field1 (mut i16))))
  ;; Arrays.
  (type $type4 (array (field i64)))
  (type $type5 (array (field (mut i64))))
  (type $type6 (array (field i8)))
  ;; References to other types, mutual recursion.
  (type $type7 (struct (field $field0 (ref $type0))))
  ;; Q: Are rec-groups supported yet?
  ;; (rec
  ;;   (type $typeA (struct (field $field0 (ref $typeB))))
  ;;   (type $typeB (struct (field $field0 (ref $typeA))))
  ;; )
  ;; Q: Are subtyping constraints supported yet?
  ;; (type $typeX (struct_subtype (field $field0 i32) $type0))
  ;; Globals using reference types.
  (global $env.imported_global (;0;) (import "env" "imported_global") (ref $type7))
  ;; Q: `none` vs `any`/`eq` in the following two examples?
  (global $global1 anyref (ref.null none))
  (global $global2 (mut eqref) (ref.null none))
  ;; Function with GC instructions and taking GC types as parameters.
  (func $func0 (param $var0 (ref $type1)) (param $var1 eqref)
    ;; Structs.
    ;; Q: Is it `struct.new_canon_default` or `struct.new_default`?
    ;; Same for arrays? Current GC overview document uses `struct.new_canon` but
    ;; Binaryen and the disassembler seem to use `struct.new_default`?
    struct.new_default $type1
    struct.get $type1 $field0
    drop
    struct.new_default $type2
    i32.const 0
    struct.set $type2 $field0
    struct.new_default $type3
    struct.get_s $type3 $field0
    drop
    struct.new_default $type3
    struct.get_u $type3 $field1
    drop
    ;; Arrays.
    ;; Q: Is array.new_fixed supposed to work?
    i32.const 0
    array.new_default $type4
    array.len
    drop
    i64.const 0
    i32.const 0
    array.new $type4
    i32.const 0
    array.get $type4
    drop
    i32.const 0
    array.new_default $type5
    i32.const 0
    i64.const 0
    array.set $type5
    i32.const 0
    array.new_default $type6
    i32.const 0
    array.get_s $type6
    drop
    i32.const 0
    array.new_default $type6
    i32.const 0
    array.get_u $type6
    drop
    ;; References.
    local.get $var1
    local.get $var1
    ref.eq
    drop
    local.get $var1
    ;; Q: Is ref.test vs ref.test_static? Same for ref.cast?
    ref.test $type0
    drop
    local.get $var0
    ref.cast $type0
    drop
    ;; Q: Correct syntax for ref.test null and ref.cast null?
    ;; (drop (ref.test_static null $type0 (local.get $var1)))
    ;; Branches.
    block $label0 (result (ref $type1))
      local.get $var0
      br_on_non_null $label0
      local.get $var0
      ;; Q: Is it br_on_static_cast or just br_on_cast? Same for br_on_cast_fail?
      br_on_cast $label0 $type1
      drop
      local.get $var0
      br_on_cast_fail $label0 $type1
      drop
      ;; Q: Correct syntax for br_on_cast null and br_on_cast_fail null?
      ;; This is not accepted:
      ;; local.get $var0
      ;; br_on_cast_static $label0 null $type1
      local.get $var0
    end $label0
    drop
  )
)
;;)---";
