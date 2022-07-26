0x5554df63c2c0     0  55                   push rbp
0x5554df63c2c1     1  4889e5               REX.W movq rbp,rsp
0x5554df63c2c4     4  6a20                 push 0x20
                    ]
0x5554df63c2c6     6  4883ec30             REX.W subq rsp,0x30
                    [ PrepareCallCFunction
0x5554df63c2ca     a  4989e2               REX.W movq r10,rsp
0x5554df63c2cd     d  4883ec08             REX.W subq rsp,0x8
0x5554df63c2d1    11  4883e4f0             REX.W andq rsp,0xf0
0x5554df63c2d5    15  4c891424             REX.W movq [rsp],r10
                    ]
0x5554df63c2d9    19  48895de0             REX.W movq [rbp-0x20],rbx
0x5554df63c2dd    1d  488975f0             REX.W movq [rbp-0x10],rsi
0x5554df63c2e1    21  488945e8             REX.W movq [rbp-0x18],rax
0x5554df63c2e5    25  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c2ec    2c  8b9297040000         movl rdx,[rdx+0x497]
0x5554df63c2f2    32  4903d6               REX.W addq rdx,r14
                    ]
0x5554df63c2f5    35  b926010000           movl rcx,0x126
0x5554df63c2fa    3a  488bf8               REX.W movq rdi,rax
0x5554df63c2fd    3d  488bf1               REX.W movq rsi,rcx
                    [ CallCFunction
0x5554df63c300    40  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x5554df63c307    47  40f6c40f             testb rsp,0xf
0x5554df63c30b    4b  7401                 jz 0x5554df63c30e  (FastNewClosure)
0x5554df63c30d    4d  cc                   int3l
                        ]
0x5554df63c30e    4e  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x5554df63c315    55  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x5554df63c31c    5c  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x5554df63c323    63  ffd0                 call rax
0x5554df63c325    65  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x5554df63c330    70  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
                    [ PrepareCallCFunction
0x5554df63c334    74  4989e2               REX.W movq r10,rsp
0x5554df63c337    77  4883ec08             REX.W subq rsp,0x8
0x5554df63c33b    7b  4883e4f0             REX.W andq rsp,0xf0
0x5554df63c33f    7f  4c891424             REX.W movq [rsp],r10
                    ]
0x5554df63c343    83  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c34a    8a  8b929b040000         movl rdx,[rdx+0x49b]
0x5554df63c350    90  4903d6               REX.W addq rdx,r14
                    ]
0x5554df63c353    93  be52000000           movl rsi,0x52
0x5554df63c358    98  488b7de0             REX.W movq rdi,[rbp-0x20]
                    [ CallCFunction
0x5554df63c35c    9c  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x5554df63c363    a3  40f6c40f             testb rsp,0xf
0x5554df63c367    a7  7401                 jz 0x5554df63c36a  (FastNewClosure)
0x5554df63c369    a9  cc                   int3l
                        ]
0x5554df63c36a    aa  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x5554df63c371    b1  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x5554df63c378    b8  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x5554df63c37f    bf  ffd0                 call rax
0x5554df63c381    c1  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x5554df63c38c    cc  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
                    [ PrepareCallCFunction
0x5554df63c390    d0  4989e2               REX.W movq r10,rsp
0x5554df63c393    d3  4883ec08             REX.W subq rsp,0x8
0x5554df63c397    d7  4883e4f0             REX.W andq rsp,0xf0
0x5554df63c39b    db  4c891424             REX.W movq [rsp],r10
                    ]
0x5554df63c39f    df  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c3a6    e6  8b929f040000         movl rdx,[rdx+0x49f]
0x5554df63c3ac    ec  4903d6               REX.W addq rdx,r14
                    ]
0x5554df63c3af    ef  be3a000000           movl rsi,0x3a
0x5554df63c3b4    f4  488b7df0             REX.W movq rdi,[rbp-0x10]
                    [ CallCFunction
0x5554df63c3b8    f8  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x5554df63c3bf    ff  40f6c40f             testb rsp,0xf
0x5554df63c3c3   103  7401                 jz 0x5554df63c3c6  (FastNewClosure)
0x5554df63c3c5   105  cc                   int3l
                        ]
0x5554df63c3c6   106  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x5554df63c3cd   10d  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x5554df63c3d4   114  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x5554df63c3db   11b  ffd0                 call rax
0x5554df63c3dd   11d  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x5554df63c3e8   128  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x5554df63c3ec   12c  488b4de0             REX.W movq rcx,[rbp-0x20]
                    [ DecompressTaggedPointer
0x5554df63c3f0   130  8b79ff               movl rdi,[rcx-0x1]
0x5554df63c3f3   133  4903fe               REX.W addq rdi,r14
                    ]
                    [ PrepareCallCFunction
0x5554df63c3f6   136  4989e2               REX.W movq r10,rsp
0x5554df63c3f9   139  4883ec08             REX.W subq rsp,0x8
0x5554df63c3fd   13d  4883e4f0             REX.W andq rsp,0xf0
0x5554df63c401   141  4c891424             REX.W movq [rsp],r10
                    ]
0x5554df63c405   145  48897dd8             REX.W movq [rbp-0x28],rdi
0x5554df63c409   149  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c410   150  8b5223               movl rdx,[rdx+0x23]
0x5554df63c413   153  4903d6               REX.W addq rdx,r14
                    ]
0x5554df63c416   156  bee8000000           movl rsi,0xe8
                    [ CallCFunction
0x5554df63c41b   15b  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x5554df63c422   162  40f6c40f             testb rsp,0xf
0x5554df63c426   166  7401                 jz 0x5554df63c429  (FastNewClosure)
0x5554df63c428   168  cc                   int3l
                        ]
0x5554df63c429   169  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x5554df63c430   170  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x5554df63c437   177  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x5554df63c43e   17e  ffd0                 call rax
0x5554df63c440   180  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x5554df63c44b   18b  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x5554df63c44f   18f  488b4dd8             REX.W movq rcx,[rbp-0x28]
0x5554df63c453   193  41398da8020000       cmpl [r13+0x2a8] (root (no_closures_cell_map)),rcx
0x5554df63c45a   19a  0f8493000000         jz 0x5554df63c4f3  (FastNewClosure)
                  -- B1 start --
0x5554df63c460   1a0  41398db8020000       cmpl [r13+0x2b8] (root (one_closure_cell_map)),rcx
0x5554df63c467   1a7  0f8416000000         jz 0x5554df63c483  (FastNewClosure)
                  -- B2 start --
                  [ Assert: IsManyClosuresCellMap(feedback_cell_map)
0x5554df63c46d   1ad  41398d88020000       cmpl [r13+0x288] (root (many_closures_cell_map)),rcx
0x5554df63c474   1b4  0f85a4040000         jnz 0x5554df63c91e  (FastNewClosure)
                  -- B4 start --
                  ] Assert
0x5554df63c47a   1ba  488b4de0             REX.W movq rcx,[rbp-0x20]
0x5554df63c47e   1be  e9db000000           jmp 0x5554df63c55e  (FastNewClosure)
                  -- B5 start --
                    [ PrepareCallCFunction
0x5554df63c483   1c3  4989e2               REX.W movq r10,rsp
0x5554df63c486   1c6  4883ec08             REX.W subq rsp,0x8
0x5554df63c48a   1ca  4883e4f0             REX.W andq rsp,0xf0
0x5554df63c48e   1ce  4c891424             REX.W movq [rsp],r10
                    ]
0x5554df63c492   1d2  498bbd88020000       REX.W movq rdi,[r13+0x288] (root (many_closures_cell_map))
0x5554df63c499   1d9  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c4a0   1e0  8b5253               movl rdx,[rdx+0x53]
0x5554df63c4a3   1e3  4903d6               REX.W addq rdx,r14
                    ]
0x5554df63c4a6   1e6  bee8000000           movl rsi,0xe8
                    [ CallCFunction
0x5554df63c4ab   1eb  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x5554df63c4b2   1f2  40f6c40f             testb rsp,0xf
0x5554df63c4b6   1f6  7401                 jz 0x5554df63c4b9  (FastNewClosure)
0x5554df63c4b8   1f8  cc                   int3l
                        ]
0x5554df63c4b9   1f9  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x5554df63c4c0   200  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x5554df63c4c7   207  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x5554df63c4ce   20e  ffd0                 call rax
0x5554df63c4d0   210  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x5554df63c4db   21b  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x5554df63c4df   21f  488b4de0             REX.W movq rcx,[rbp-0x20]
0x5554df63c4e3   223  4d8b8588020000       REX.W movq r8,[r13+0x288] (root (many_closures_cell_map))
0x5554df63c4ea   22a  448941ff             movl [rcx-0x1],r8
0x5554df63c4ee   22e  e96b000000           jmp 0x5554df63c55e  (FastNewClosure)
                  -- B6 start --
                    [ PrepareCallCFunction
0x5554df63c4f3   233  4989e2               REX.W movq r10,rsp
0x5554df63c4f6   236  4883ec08             REX.W subq rsp,0x8
0x5554df63c4fa   23a  4883e4f0             REX.W andq rsp,0xf0
0x5554df63c4fe   23e  4c891424             REX.W movq [rsp],r10
                    ]
0x5554df63c502   242  498bbdb8020000       REX.W movq rdi,[r13+0x2b8] (root (one_closure_cell_map))
0x5554df63c509   249  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c510   250  8b5253               movl rdx,[rdx+0x53]
0x5554df63c513   253  4903d6               REX.W addq rdx,r14
                    ]
0x5554df63c516   256  bee8000000           movl rsi,0xe8
                    [ CallCFunction
0x5554df63c51b   25b  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x5554df63c522   262  40f6c40f             testb rsp,0xf
0x5554df63c526   266  7401                 jz 0x5554df63c529  (FastNewClosure)
0x5554df63c528   268  cc                   int3l
                        ]
0x5554df63c529   269  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x5554df63c530   270  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x5554df63c537   277  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x5554df63c53e   27e  ffd0                 call rax
0x5554df63c540   280  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x5554df63c54b   28b  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x5554df63c54f   28f  488b4de0             REX.W movq rcx,[rbp-0x20]
0x5554df63c553   293  4d8b85b8020000       REX.W movq r8,[r13+0x2b8] (root (one_closure_cell_map))
0x5554df63c55a   29a  448941ff             movl [rcx-0x1],r8
                  -- B7 start --
0x5554df63c55e   29e  4c8b45e8             REX.W movq r8,[rbp-0x18]
0x5554df63c562   2a2  458b481b             movl r9,[r8+0x1b]
                    [ AssertZeroExtended
0x5554df63c566   2a6  49ba0000000001000000 REX.W movq r10,0x100000000
0x5554df63c570   2b0  4d3bd1               REX.W cmpq r10,r9
0x5554df63c573   2b3  770b                 ja 0x5554df63c580  (FastNewClosure)
                      [ Abort
                  Abort message: 
                  32 bit value in register is not zero-extended
0x5554df63c575   2b5  ba02000000           movl rdx,0x2
0x5554df63c57a   2ba  e8414e1200           call 0x5554df7613c0  (Abort)
0x5554df63c57f   2bf  cc                   int3l
                      ]
                    ]
0x5554df63c580   2c0  49c1e90e             REX.W shrq r9, 14
0x5554df63c584   2c4  4183e11f             andl r9,0x1f
                  [ Assert: UintPtrLessThanOrEqual( function_map_index, IntPtrConstant(Context::LAST_FUNCTION_MAP_INDEX))
0x5554df63c588   2c8  4981c1c1000000       REX.W addq r9,0xc1
0x5554df63c58f   2cf  4c894dd0             REX.W movq [rbp-0x30],r9
0x5554df63c593   2d3  4981f9d0000000       REX.W cmpq r9,0xd0
0x5554df63c59a   2da  0f87e3030000         ja 0x5554df63c983  (FastNewClosure)
                  -- B9 start --
0x5554df63c5a0   2e0  4c8b5df0             REX.W movq r11,[rbp-0x10]
                    [ DecompressTaggedPointer
0x5554df63c5a4   2e4  418b7bff             movl rdi,[r11-0x1]
0x5554df63c5a8   2e8  4903fe               REX.W addq rdi,r14
                    ]
                  ] Assert
                    [ PrepareCallCFunction
0x5554df63c5ab   2eb  4989e2               REX.W movq r10,rsp
0x5554df63c5ae   2ee  4883ec08             REX.W subq rsp,0x8
0x5554df63c5b2   2f2  4883e4f0             REX.W andq rsp,0xf0
0x5554df63c5b6   2f6  4c891424             REX.W movq [rsp],r10
                    ]
0x5554df63c5ba   2fa  48897dd8             REX.W movq [rbp-0x28],rdi
0x5554df63c5be   2fe  bee8000000           movl rsi,0xe8
0x5554df63c5c3   303  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c5ca   30a  8b5223               movl rdx,[rdx+0x23]
0x5554df63c5cd   30d  4903d6               REX.W addq rdx,r14
                    ]
                    [ CallCFunction
0x5554df63c5d0   310  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x5554df63c5d7   317  40f6c40f             testb rsp,0xf
0x5554df63c5db   31b  7401                 jz 0x5554df63c5de  (FastNewClosure)
0x5554df63c5dd   31d  cc                   int3l
                        ]
0x5554df63c5de   31e  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x5554df63c5e5   325  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x5554df63c5ec   32c  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x5554df63c5f3   333  ffd0                 call rax
0x5554df63c5f5   335  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x5554df63c600   340  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x5554df63c604   344  488b4dd8             REX.W movq rcx,[rbp-0x28]
                    [ DecompressAnyTagged
0x5554df63c608   348  8b7913               movl rdi,[rcx+0x13]
0x5554df63c60b   34b  4903fe               REX.W addq rdi,r14
                    ]
                    [ PrepareCallCFunction
0x5554df63c60e   34e  4989e2               REX.W movq r10,rsp
0x5554df63c611   351  4883ec08             REX.W subq rsp,0x8
0x5554df63c615   355  4883e4f0             REX.W andq rsp,0xf0
0x5554df63c619   359  4c891424             REX.W movq [rsp],r10
                    ]
0x5554df63c61d   35d  48897dd8             REX.W movq [rbp-0x28],rdi
0x5554df63c621   361  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c628   368  8b524f               movl rdx,[rdx+0x4f]
0x5554df63c62b   36b  4903d6               REX.W addq rdx,r14
                    ]
0x5554df63c62e   36e  bef8000000           movl rsi,0xf8
                    [ CallCFunction
0x5554df63c633   373  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x5554df63c63a   37a  40f6c40f             testb rsp,0xf
0x5554df63c63e   37e  7401                 jz 0x5554df63c641  (FastNewClosure)
0x5554df63c640   380  cc                   int3l
                        ]
0x5554df63c641   381  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x5554df63c648   388  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x5554df63c64f   38f  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x5554df63c656   396  ffd0                 call rax
0x5554df63c658   398  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x5554df63c663   3a3  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
                  [ Assert: TaggedIsNotSmi(reference.object)
0x5554df63c667   3a7  f645d801             testb [rbp-0x28],0x1
0x5554df63c66b   3ab  0f8429030000         jz 0x5554df63c99a  (FastNewClosure)
                  -- B11 start --
0x5554df63c671   3b1  488b4dd8             REX.W movq rcx,[rbp-0x28]
                    [ DecompressTaggedSigned
0x5554df63c675   3b5  8b7903               movl rdi,[rcx+0x3]
                    ]
                  ] Assert
                    [ PrepareCallCFunction
0x5554df63c678   3b8  4989e2               REX.W movq r10,rsp
0x5554df63c67b   3bb  4883ec08             REX.W subq rsp,0x8
0x5554df63c67f   3bf  4883e4f0             REX.W andq rsp,0xf0
0x5554df63c683   3c3  4c891424             REX.W movq [rsp],r10
                    ]
0x5554df63c687   3c7  48897dc8             REX.W movq [rbp-0x38],rdi
0x5554df63c68b   3cb  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c692   3d2  8b520f               movl rdx,[rdx+0xf]
0x5554df63c695   3d5  4903d6               REX.W addq rdx,r14
                    ]
0x5554df63c698   3d8  be02000000           movl rsi,0x2
                    [ CallCFunction
0x5554df63c69d   3dd  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x5554df63c6a4   3e4  40f6c40f             testb rsp,0xf
0x5554df63c6a8   3e8  7401                 jz 0x5554df63c6ab  (FastNewClosure)
0x5554df63c6aa   3ea  cc                   int3l
                        ]
0x5554df63c6ab   3eb  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x5554df63c6b2   3f2  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x5554df63c6b9   3f9  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x5554df63c6c0   400  ffd0                 call rax
0x5554df63c6c2   402  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x5554df63c6cd   40d  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x5554df63c6d1   411  48634dc8             REX.W movsxlq rcx,[rbp-0x38]
0x5554df63c6d5   415  48d1f9               REX.W sarq rcx, 1
0x5554df63c6d8   418  4c8b45d0             REX.W movq r8,[rbp-0x30]
0x5554df63c6dc   41c  4c3bc1               REX.W cmpq r8,rcx
0x5554df63c6df   41f  0f8225000000         jc 0x5554df63c70a  (FastNewClosure)
                  -- B12 start --
0x5554df63c6e5   425  498b8d20180000       REX.W movq rcx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c6ec   42c  8b898b000000         movl rcx,[rcx+0x8b]
0x5554df63c6f2   432  4903ce               REX.W addq rcx,r14
                    ]
0x5554df63c6f5   435  51                   push rcx
0x5554df63c6f6   436  498b9d583e0000       REX.W movq rbx,[r13+0x3e58] (external reference (Runtime::GlobalPrint))
0x5554df63c6fd   43d  b801000000           movl rax,0x1
0x5554df63c702   442  33f6                 xorl rsi,rsi
0x5554df63c704   444  e877633900           call 0x5554df9d2a80  (CEntry_Return1_DontSaveFPRegs_ArgvOnStack_NoBuiltinExit)
0x5554df63c709   449  cc                   int3l
                  -- B13 start --
0x5554df63c70a   44a  488b4dd8             REX.W movq rcx,[rbp-0x28]
                    [ DecompressAnyTagged
0x5554df63c70e   44e  428b7c8107           movl rdi,[rcx+r8*4+0x7]
0x5554df63c713   453  4903fe               REX.W addq rdi,r14
                    ]
                  [ Assert: TaggedIsNotSmi(reference.object)
                  ] Assert
                    [ PrepareCallCFunction
0x5554df63c716   456  4989e2               REX.W movq r10,rsp
0x5554df63c719   459  4883ec08             REX.W subq rsp,0x8
0x5554df63c71d   45d  4883e4f0             REX.W andq rsp,0xf0
0x5554df63c721   461  4c891424             REX.W movq [rsp],r10
                    ]
0x5554df63c725   465  48897dd8             REX.W movq [rbp-0x28],rdi
0x5554df63c729   469  33f6                 xorl rsi,rsi
0x5554df63c72b   46b  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c732   472  8b520f               movl rdx,[rdx+0xf]
0x5554df63c735   475  4903d6               REX.W addq rdx,r14
                    ]
                    [ CallCFunction
0x5554df63c738   478  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x5554df63c73f   47f  40f6c40f             testb rsp,0xf
0x5554df63c743   483  7401                 jz 0x5554df63c746  (FastNewClosure)
0x5554df63c745   485  cc                   int3l
                        ]
0x5554df63c746   486  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x5554df63c74d   48d  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x5554df63c754   494  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x5554df63c75b   49b  ffd0                 call rax
0x5554df63c75d   49d  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x5554df63c768   4a8  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
                    [ PrepareCallCFunction
0x5554df63c76c   4ac  4989e2               REX.W movq r10,rsp
0x5554df63c76f   4af  4883ec08             REX.W subq rsp,0x8
0x5554df63c773   4b3  4883e4f0             REX.W andq rsp,0xf0
0x5554df63c777   4b7  4c891424             REX.W movq [rsp],r10
                    ]
0x5554df63c77b   4bb  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c782   4c2  8b92a3040000         movl rdx,[rdx+0x4a3]
0x5554df63c788   4c8  4903d6               REX.W addq rdx,r14
                    ]
0x5554df63c78b   4cb  488b7dd8             REX.W movq rdi,[rbp-0x28]
0x5554df63c78f   4cf  bee8000000           movl rsi,0xe8
                    [ CallCFunction
0x5554df63c794   4d4  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x5554df63c79b   4db  40f6c40f             testb rsp,0xf
0x5554df63c79f   4df  7401                 jz 0x5554df63c7a2  (FastNewClosure)
0x5554df63c7a1   4e1  cc                   int3l
                        ]
0x5554df63c7a2   4e2  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x5554df63c7a9   4e9  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x5554df63c7b0   4f0  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x5554df63c7b7   4f7  ffd0                 call rax
0x5554df63c7b9   4f9  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x5554df63c7c4   504  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x5554df63c7c8   508  488b4dd8             REX.W movq rcx,[rbp-0x28]
0x5554df63c7cc   50c  440fb64103           movzxbl r8,[rcx+0x3]
                    [ AssertZeroExtended
0x5554df63c7d1   511  4c8b1590fdffff       REX.W movq r10,[rip+0xfffffd90]
0x5554df63c7d8   518  4d3bd0               REX.W cmpq r10,r8
0x5554df63c7db   51b  770b                 ja 0x5554df63c7e8  (FastNewClosure)
                      [ Abort
                  Abort message: 
                  32 bit value in register is not zero-extended
0x5554df63c7dd   51d  ba02000000           movl rdx,0x2
0x5554df63c7e2   522  e8d94b1200           call 0x5554df7613c0  (Abort)
0x5554df63c7e7   527  cc                   int3l
                      ]
                    ]
0x5554df63c7e8   528  4d63c0               REX.W movsxlq r8,r8
0x5554df63c7eb   52b  4a8d148500000000     REX.W leaq rdx,[r8*4+0x0]
0x5554df63c7f3   533  4d8b8520180000       REX.W movq r8,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c7fa   53a  458b80a7040000       movl r8,[r8+0x4a7]
0x5554df63c801   541  4d03c6               REX.W addq r8,r14
                    ]
0x5554df63c804   544  4150                 push r8
0x5554df63c806   546  488955d0             REX.W movq [rbp-0x30],rdx
0x5554df63c80a   54a  498b9d583e0000       REX.W movq rbx,[r13+0x3e58] (external reference (Runtime::GlobalPrint))
0x5554df63c811   551  b801000000           movl rax,0x1
0x5554df63c816   556  33f6                 xorl rsi,rsi
0x5554df63c818   558  e863623900           call 0x5554df9d2a80  (CEntry_Return1_DontSaveFPRegs_ArgvOnStack_NoBuiltinExit)
                  === begin Allocate ===
                  Allocate
                  [ Assert: IsRegularHeapObjectSize(size_in_bytes)
0x5554df63c81d   55d  48817dd000000200     REX.W cmpq [rbp-0x30],0x20000
0x5554df63c825   565  cc                   int3l
                  -- B15 start --
0x5554df63c826   566  878301000049         xchgl rax,[rbx+0x49000001]
0x5554df63c82c   56c  8b8df8c90000         movl rcx,[rbp+0xc9f8]
0x5554df63c832   572  4883c107             REX.W addq rcx,0x7
0x5554df63c836   576  4883e1f8             REX.W andq rcx,0xf8
                  ] Assert
                  === OptimizedAllocate ===
                  === RawMachineAssembler::OptimizedAllocate ===
0x5554df63c83a   57a  488b55d0             REX.W movq rdx,[rbp-0x30]
0x5554df63c83e   57e  4c8d040a             REX.W leaq r8,[rdx+rcx*1]
0x5554df63c842   582  4d398500ca0000       REX.W cmpq [r13+0xca00] (external value (Heap::NewSpaceAllocationLimitAddress())),r8
0x5554df63c849   589  0f8673010000         jna 0x5554df63c9c2  (FastNewClosure)
                  -- B17 start --
0x5554df63c84f   58f  4d8985f8c90000       REX.W movq [r13+0xc9f8] (external value (Heap::NewSpaceAllocationTopAddress())),r8
0x5554df63c856   596  4883c101             REX.W addq rcx,0x1
                  -- B18 start --
                  === done OptimizedAllocate ===
                  === end Allocate ===
0x5554df63c85a   59a  4c8b45d8             REX.W movq r8,[rbp-0x28]
0x5554df63c85e   59e  448941ff             movl [rcx-0x1],r8
                  [ Assert: IsClearWord32<Map::Bits3::ConstructionCounterBits>( LoadMapBitField3(map))
0x5554df63c862   5a2  41f7400b000000e0     testl [r8+0xb],0xe0000000
0x5554df63c86a   5aa  0f8563010000         jnz 0x5554df63c9d3  (FastNewClosure)
                  -- B19 start --
                  ] Assert
0x5554df63c870   5b0  4c8d4aff             REX.W leaq r9,[rdx-0x1]
0x5554df63c874   5b4  4983f91b             REX.W cmpq r9,0x1b
0x5554df63c878   5b8  0f8450000000         jz 0x5554df63c8ce  (FastNewClosure)
                  -- B20 start --
0x5554df63c87e   5be  4d8b9d30010000       REX.W movq r11,[r13+0x130] (root (undefined_value))
0x5554df63c885   5c5  660f1f840000000000   nop
0x5554df63c88e   5ce  660f1f840000000000   nop
0x5554df63c897   5d7  660f1f840000000000   nop
0x5554df63c8a0   5e0  660f1f840000000000   nop
0x5554df63c8a9   5e9  660f1f840000000000   nop
0x5554df63c8b2   5f2  660f1f840000000000   nop
0x5554df63c8bb   5fb  0f1f440000           nop
                  -- B22 start (in loop 21) --
                  -- B21 start (loop up to 23) --
0x5554df63c8c0   600  4983e904             REX.W subq r9,0x4
0x5554df63c8c4   604  45891c09             movl [r9+rcx*1],r11
0x5554df63c8c8   608  4983f91b             REX.W cmpq r9,0x1b
0x5554df63c8cc   60c  75f2                 jnz 0x5554df63c8c0  (FastNewClosure)
                  -- B23 start --
                  -- B24 start --
                  -- B25 start --
0x5554df63c8ce   60e  4d8b8df8010000       REX.W movq r9,[r13+0x1f8] (root (empty_fixed_array))
0x5554df63c8d5   615  44894903             movl [rcx+0x3],r9
0x5554df63c8d9   619  44894907             movl [rcx+0x7],r9
0x5554df63c8dd   61d  41f6400980           testb [r8+0x9],0x80
0x5554df63c8e2   622  0f840b000000         jz 0x5554df63c8f3  (FastNewClosure)
                  -- B26 start --
                  -- B27 start --
0x5554df63c8e8   628  4d8b8538010000       REX.W movq r8,[r13+0x138] (root (the_hole_value))
0x5554df63c8ef   62f  4489411b             movl [rcx+0x1b],r8
                  -- B28 start (deconstruct frame) --
0x5554df63c8f3   633  4c8b45e0             REX.W movq r8,[rbp-0x20]
0x5554df63c8f7   637  44894113             movl [rcx+0x13],r8
0x5554df63c8fb   63b  4c8b45e8             REX.W movq r8,[rbp-0x18]
0x5554df63c8ff   63f  4489410b             movl [rcx+0xb],r8
0x5554df63c903   643  4c8b45f0             REX.W movq r8,[rbp-0x10]
0x5554df63c907   647  4489410f             movl [rcx+0xf],r8
0x5554df63c90b   64b  4d8b85e88a0000       REX.W movq r8,[r13+0x8ae8] (builtin (CompileLazy))
0x5554df63c912   652  44894117             movl [rcx+0x17],r8
0x5554df63c916   656  488bc1               REX.W movq rax,rcx
0x5554df63c919   659  488be5               REX.W movq rsp,rbp
0x5554df63c91c   65c  5d                   pop rbp
0x5554df63c91d   65d  c3                   retl
                  -- B30 start (no frame) --
                  -- B3 start (deferred) --
0x5554df63c91e   65e  4d8b8520180000       REX.W movq r8,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c925   665  458b80ab040000       movl r8,[r8+0x4ab]
0x5554df63c92c   66c  4d03c6               REX.W addq r8,r14
                    ]
0x5554df63c92f   66f  4150                 push r8
0x5554df63c931   671  51                   push rcx
0x5554df63c932   672  498b9dd03f0000       REX.W movq rbx,[r13+0x3fd0] (external reference (Runtime::PrintWithNameForAssert))
0x5554df63c939   679  b802000000           movl rax,0x2
0x5554df63c93e   67e  33f6                 xorl rsi,rsi
0x5554df63c940   680  e83b613900           call 0x5554df9d2a80  (CEntry_Return1_DontSaveFPRegs_ArgvOnStack_NoBuiltinExit)
0x5554df63c945   685  498b8d20180000       REX.W movq rcx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c94c   68c  8b89af040000         movl rcx,[rcx+0x4af]
0x5554df63c952   692  4903ce               REX.W addq rcx,r14
                    ]
0x5554df63c955   695  51                   push rcx
0x5554df63c956   696  ff75e0               push [rbp-0x20]
0x5554df63c959   699  498b9dd03f0000       REX.W movq rbx,[r13+0x3fd0] (external reference (Runtime::PrintWithNameForAssert))
0x5554df63c960   6a0  b802000000           movl rax,0x2
0x5554df63c965   6a5  33f6                 xorl rsi,rsi
0x5554df63c967   6a7  e814613900           call 0x5554df9d2a80  (CEntry_Return1_DontSaveFPRegs_ArgvOnStack_NoBuiltinExit)
0x5554df63c96c   6ac  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c973   6b3  8b92b3040000         movl rdx,[rdx+0x4b3]
0x5554df63c979   6b9  4903d6               REX.W addq rdx,r14
                    ]
                    [ Frame: NO_FRAME_TYPE
0x5554df63c97c   6bc  e8ff4a1200           call 0x5554df761480  (AbortCSADcheck)
                    ]
0x5554df63c981   6c1  cc                   int3l
0x5554df63c982   6c2  cc                   int3l
                  -- B8 start (deferred) --
0x5554df63c983   6c3  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c98a   6ca  8b92b7040000         movl rdx,[rdx+0x4b7]
0x5554df63c990   6d0  4903d6               REX.W addq rdx,r14
                    ]
                    [ Frame: NO_FRAME_TYPE
0x5554df63c993   6d3  e8e84a1200           call 0x5554df761480  (AbortCSADcheck)
                    ]
0x5554df63c998   6d8  cc                   int3l
0x5554df63c999   6d9  cc                   int3l
                  -- B10 start (deferred) --
0x5554df63c99a   6da  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c9a1   6e1  8b5213               movl rdx,[rdx+0x13]
0x5554df63c9a4   6e4  4903d6               REX.W addq rdx,r14
                    ]
                    [ Frame: NO_FRAME_TYPE
0x5554df63c9a7   6e7  e8d44a1200           call 0x5554df761480  (AbortCSADcheck)
                    ]
0x5554df63c9ac   6ec  cc                   int3l
0x5554df63c9ad   6ed  cc                   int3l
                  -- B14 start (deferred) --
0x5554df63c9ae   6ee  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c9b5   6f5  8b5263               movl rdx,[rdx+0x63]
0x5554df63c9b8   6f8  4903d6               REX.W addq rdx,r14
                    ]
                    [ Frame: NO_FRAME_TYPE
0x5554df63c9bb   6fb  e8c04a1200           call 0x5554df761480  (AbortCSADcheck)
                    ]
0x5554df63c9c0   700  cc                   int3l
0x5554df63c9c1   701  cc                   int3l
                  -- B16 start (deferred) --
0x5554df63c9c2   702  e879ce0000           call 0x5554df649840  (AllocateRegularInYoungGeneration)
0x5554df63c9c7   707  488bc8               REX.W movq rcx,rax
0x5554df63c9ca   70a  488b55d0             REX.W movq rdx,[rbp-0x30]
0x5554df63c9ce   70e  e987feffff           jmp 0x5554df63c85a  (FastNewClosure)
                  -- B29 start (deferred) --
0x5554df63c9d3   713  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x5554df63c9da   71a  8b92bb040000         movl rdx,[rdx+0x4bb]
0x5554df63c9e0   720  4903d6               REX.W addq rdx,r14
                    ]
                    [ Frame: NO_FRAME_TYPE
0x5554df63c9e3   723  e8984a1200           call 0x5554df761480  (AbortCSADcheck)
                    ]
0x5554df63c9e8   728  cc                   int3l
0x5554df63c9e9   729  cc                   int3l
0x5554df63c9ea   72a  90                   nop
0x5554df63c9eb   72b  90                   nop