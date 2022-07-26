x7fff7f5fdd80     0  55                   push rbp
0x7fff7f5fdd81     1  4889e5               REX.W movq rbp,rsp
0x7fff7f5fdd84     4  6a20                 push 0x20
                    ]
0x7fff7f5fdd86     6  4883ec30             REX.W subq rsp,0x30
                    [ PrepareCallCFunction
0x7fff7f5fdd8a     a  4989e2               REX.W movq r10,rsp
0x7fff7f5fdd8d     d  4883ec08             REX.W subq rsp,0x8
0x7fff7f5fdd91    11  4883e4f0             REX.W andq rsp,0xf0
0x7fff7f5fdd95    15  4c891424             REX.W movq [rsp],r10
                    ]
0x7fff7f5fdd99    19  48895de0             REX.W movq [rbp-0x20],rbx
0x7fff7f5fdd9d    1d  488975f0             REX.W movq [rbp-0x10],rsi
0x7fff7f5fdda1    21  488945e8             REX.W movq [rbp-0x18],rax
0x7fff7f5fdda5    25  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fddac    2c  8b92b3040000         movl rdx,[rdx+0x4b3]
0x7fff7f5fddb2    32  4903d6               REX.W addq rdx,r14
                    ]
0x7fff7f5fddb5    35  b926010000           movl rcx,0x126
0x7fff7f5fddba    3a  488bf8               REX.W movq rdi,rax
0x7fff7f5fddbd    3d  488bf1               REX.W movq rsi,rcx
                    [ CallCFunction
0x7fff7f5fddc0    40  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x7fff7f5fddc7    47  40f6c40f             testb rsp,0xf
0x7fff7f5fddcb    4b  7401                 jz 0x7fff7f5fddce  (FastNewClosure)
0x7fff7f5fddcd    4d  cc                   int3l
                        ]
0x7fff7f5fddce    4e  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x7fff7f5fddd5    55  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x7fff7f5fdddc    5c  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x7fff7f5fdde3    63  ffd0                 call rax
0x7fff7f5fdde5    65  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x7fff7f5fddf0    70  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
                    [ PrepareCallCFunction
0x7fff7f5fddf4    74  4989e2               REX.W movq r10,rsp
0x7fff7f5fddf7    77  4883ec08             REX.W subq rsp,0x8
0x7fff7f5fddfb    7b  4883e4f0             REX.W andq rsp,0xf0
0x7fff7f5fddff    7f  4c891424             REX.W movq [rsp],r10
                    ]
0x7fff7f5fde03    83  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fde0a    8a  8b92b7040000         movl rdx,[rdx+0x4b7]
0x7fff7f5fde10    90  4903d6               REX.W addq rdx,r14
                    ]
0x7fff7f5fde13    93  be52000000           movl rsi,0x52
0x7fff7f5fde18    98  488b7de0             REX.W movq rdi,[rbp-0x20]
                    [ CallCFunction
0x7fff7f5fde1c    9c  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x7fff7f5fde23    a3  40f6c40f             testb rsp,0xf
0x7fff7f5fde27    a7  7401                 jz 0x7fff7f5fde2a  (FastNewClosure)
0x7fff7f5fde29    a9  cc                   int3l
                        ]
0x7fff7f5fde2a    aa  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x7fff7f5fde31    b1  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x7fff7f5fde38    b8  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x7fff7f5fde3f    bf  ffd0                 call rax
0x7fff7f5fde41    c1  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x7fff7f5fde4c    cc  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
                    [ PrepareCallCFunction
0x7fff7f5fde50    d0  4989e2               REX.W movq r10,rsp
0x7fff7f5fde53    d3  4883ec08             REX.W subq rsp,0x8
0x7fff7f5fde57    d7  4883e4f0             REX.W andq rsp,0xf0
0x7fff7f5fde5b    db  4c891424             REX.W movq [rsp],r10
                    ]
0x7fff7f5fde5f    df  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fde66    e6  8b92bb040000         movl rdx,[rdx+0x4bb]
0x7fff7f5fde6c    ec  4903d6               REX.W addq rdx,r14
                    ]
0x7fff7f5fde6f    ef  be3a000000           movl rsi,0x3a
0x7fff7f5fde74    f4  488b7df0             REX.W movq rdi,[rbp-0x10]
                    [ CallCFunction
0x7fff7f5fde78    f8  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x7fff7f5fde7f    ff  40f6c40f             testb rsp,0xf
0x7fff7f5fde83   103  7401                 jz 0x7fff7f5fde86  (FastNewClosure)
0x7fff7f5fde85   105  cc                   int3l
                        ]
0x7fff7f5fde86   106  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x7fff7f5fde8d   10d  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x7fff7f5fde94   114  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x7fff7f5fde9b   11b  ffd0                 call rax
0x7fff7f5fde9d   11d  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x7fff7f5fdea8   128  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x7fff7f5fdeac   12c  488b4de0             REX.W movq rcx,[rbp-0x20]
                    [ DecompressTaggedPointer
0x7fff7f5fdeb0   130  8b79ff               movl rdi,[rcx-0x1]
0x7fff7f5fdeb3   133  4903fe               REX.W addq rdi,r14
                    ]
                    [ PrepareCallCFunction
0x7fff7f5fdeb6   136  4989e2               REX.W movq r10,rsp
0x7fff7f5fdeb9   139  4883ec08             REX.W subq rsp,0x8
0x7fff7f5fdebd   13d  4883e4f0             REX.W andq rsp,0xf0
0x7fff7f5fdec1   141  4c891424             REX.W movq [rsp],r10
                    ]
0x7fff7f5fdec5   145  48897dd8             REX.W movq [rbp-0x28],rdi
0x7fff7f5fdec9   149  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fded0   150  8b5223               movl rdx,[rdx+0x23]
0x7fff7f5fded3   153  4903d6               REX.W addq rdx,r14
                    ]
0x7fff7f5fded6   156  bee8000000           movl rsi,0xe8
                    [ CallCFunction
0x7fff7f5fdedb   15b  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x7fff7f5fdee2   162  40f6c40f             testb rsp,0xf
0x7fff7f5fdee6   166  7401                 jz 0x7fff7f5fdee9  (FastNewClosure)
0x7fff7f5fdee8   168  cc                   int3l
                        ]
0x7fff7f5fdee9   169  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x7fff7f5fdef0   170  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x7fff7f5fdef7   177  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x7fff7f5fdefe   17e  ffd0                 call rax
0x7fff7f5fdf00   180  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x7fff7f5fdf0b   18b  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x7fff7f5fdf0f   18f  488b4dd8             REX.W movq rcx,[rbp-0x28]
0x7fff7f5fdf13   193  41398da8020000       cmpl [r13+0x2a8] (root (no_closures_cell_map)),rcx
0x7fff7f5fdf1a   19a  0f848c000000         jz 0x7fff7f5fdfac  (FastNewClosure)
                  -- B1 start --
0x7fff7f5fdf20   1a0  41398db8020000       cmpl [r13+0x2b8] (root (one_closure_cell_map)),rcx
0x7fff7f5fdf27   1a7  7416                 jz 0x7fff7f5fdf3f  (FastNewClosure)
                  -- B2 start --
                  [ Assert: IsManyClosuresCellMap(feedback_cell_map)
0x7fff7f5fdf29   1a9  41398d88020000       cmpl [r13+0x288] (root (many_closures_cell_map)),rcx
0x7fff7f5fdf30   1b0  0f8524040000         jnz 0x7fff7f5fe35a  (FastNewClosure)
                  -- B4 start --
                  ] Assert
0x7fff7f5fdf36   1b6  488b4de0             REX.W movq rcx,[rbp-0x20]
0x7fff7f5fdf3a   1ba  e9d8000000           jmp 0x7fff7f5fe017  (FastNewClosure)
                  -- B5 start --
                    [ PrepareCallCFunction
0x7fff7f5fdf3f   1bf  4989e2               REX.W movq r10,rsp
0x7fff7f5fdf42   1c2  4883ec08             REX.W subq rsp,0x8
0x7fff7f5fdf46   1c6  4883e4f0             REX.W andq rsp,0xf0
0x7fff7f5fdf4a   1ca  4c891424             REX.W movq [rsp],r10
                    ]
0x7fff7f5fdf4e   1ce  498bbd88020000       REX.W movq rdi,[r13+0x288] (root (many_closures_cell_map))
0x7fff7f5fdf55   1d5  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fdf5c   1dc  8b5253               movl rdx,[rdx+0x53]
0x7fff7f5fdf5f   1df  4903d6               REX.W addq rdx,r14
                    ]
0x7fff7f5fdf62   1e2  bee8000000           movl rsi,0xe8
                    [ CallCFunction
0x7fff7f5fdf67   1e7  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x7fff7f5fdf6e   1ee  40f6c40f             testb rsp,0xf
0x7fff7f5fdf72   1f2  7401                 jz 0x7fff7f5fdf75  (FastNewClosure)
0x7fff7f5fdf74   1f4  cc                   int3l
                        ]
0x7fff7f5fdf75   1f5  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x7fff7f5fdf7c   1fc  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x7fff7f5fdf83   203  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x7fff7f5fdf8a   20a  ffd0                 call rax
0x7fff7f5fdf8c   20c  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x7fff7f5fdf97   217  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x7fff7f5fdf9b   21b  488b4de0             REX.W movq rcx,[rbp-0x20]
0x7fff7f5fdf9f   21f  4d8b8588020000       REX.W movq r8,[r13+0x288] (root (many_closures_cell_map))
0x7fff7f5fdfa6   226  448941ff             movl [rcx-0x1],r8
0x7fff7f5fdfaa   22a  eb6b                 jmp 0x7fff7f5fe017  (FastNewClosure)
                  -- B6 start --
                    [ PrepareCallCFunction
0x7fff7f5fdfac   22c  4989e2               REX.W movq r10,rsp
0x7fff7f5fdfaf   22f  4883ec08             REX.W subq rsp,0x8
0x7fff7f5fdfb3   233  4883e4f0             REX.W andq rsp,0xf0
0x7fff7f5fdfb7   237  4c891424             REX.W movq [rsp],r10
                    ]
0x7fff7f5fdfbb   23b  498bbdb8020000       REX.W movq rdi,[r13+0x2b8] (root (one_closure_cell_map))
0x7fff7f5fdfc2   242  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fdfc9   249  8b5253               movl rdx,[rdx+0x53]
0x7fff7f5fdfcc   24c  4903d6               REX.W addq rdx,r14
                    ]
0x7fff7f5fdfcf   24f  bee8000000           movl rsi,0xe8
                    [ CallCFunction
0x7fff7f5fdfd4   254  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x7fff7f5fdfdb   25b  40f6c40f             testb rsp,0xf
0x7fff7f5fdfdf   25f  7401                 jz 0x7fff7f5fdfe2  (FastNewClosure)
0x7fff7f5fdfe1   261  cc                   int3l
                        ]
0x7fff7f5fdfe2   262  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x7fff7f5fdfe9   269  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x7fff7f5fdff0   270  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x7fff7f5fdff7   277  ffd0                 call rax
0x7fff7f5fdff9   279  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x7fff7f5fe004   284  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x7fff7f5fe008   288  488b4de0             REX.W movq rcx,[rbp-0x20]
0x7fff7f5fe00c   28c  4d8b85b8020000       REX.W movq r8,[r13+0x2b8] (root (one_closure_cell_map))
0x7fff7f5fe013   293  448941ff             movl [rcx-0x1],r8
                  -- B7 start --
0x7fff7f5fe017   297  4c8b45e8             REX.W movq r8,[rbp-0x18]
0x7fff7f5fe01b   29b  458b481b             movl r9,[r8+0x1b]
                    [ AssertZeroExtended
0x7fff7f5fe01f   29f  49ba0000000001000000 REX.W movq r10,0x100000000
0x7fff7f5fe029   2a9  4d3bd1               REX.W cmpq r10,r9
0x7fff7f5fe02c   2ac  770b                 ja 0x7fff7f5fe039  (FastNewClosure)
                      [ Abort
                  Abort message: 
                  32 bit value in register is not zero-extended
0x7fff7f5fe02e   2ae  ba02000000           movl rdx,0x2
0x7fff7f5fe033   2b3  e8887c1500           call 0x7fff7f755cc0  (Abort)
0x7fff7f5fe038   2b8  cc                   int3l
                      ]
                    ]
0x7fff7f5fe039   2b9  49c1e90e             REX.W shrq r9, 14
0x7fff7f5fe03d   2bd  4183e11f             andl r9,0x1f
                  [ Assert: UintPtrLessThanOrEqual( function_map_index, IntPtrConstant(Context::LAST_FUNCTION_MAP_INDEX))
0x7fff7f5fe041   2c1  4981c1c1000000       REX.W addq r9,0xc1
0x7fff7f5fe048   2c8  4c894dd0             REX.W movq [rbp-0x30],r9
0x7fff7f5fe04c   2cc  4981f9d0000000       REX.W cmpq r9,0xd0
0x7fff7f5fe053   2d3  0f8766030000         ja 0x7fff7f5fe3bf  (FastNewClosure)
                  -- B9 start --
0x7fff7f5fe059   2d9  4c8b5df0             REX.W movq r11,[rbp-0x10]
                    [ DecompressTaggedPointer
0x7fff7f5fe05d   2dd  418b7bff             movl rdi,[r11-0x1]
0x7fff7f5fe061   2e1  4903fe               REX.W addq rdi,r14
                    ]
                  ] Assert
                    [ PrepareCallCFunction
0x7fff7f5fe064   2e4  4989e2               REX.W movq r10,rsp
0x7fff7f5fe067   2e7  4883ec08             REX.W subq rsp,0x8
0x7fff7f5fe06b   2eb  4883e4f0             REX.W andq rsp,0xf0
0x7fff7f5fe06f   2ef  4c891424             REX.W movq [rsp],r10
                    ]
0x7fff7f5fe073   2f3  48897dd8             REX.W movq [rbp-0x28],rdi
0x7fff7f5fe077   2f7  bee8000000           movl rsi,0xe8
0x7fff7f5fe07c   2fc  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe083   303  8b5223               movl rdx,[rdx+0x23]
0x7fff7f5fe086   306  4903d6               REX.W addq rdx,r14
                    ]
                    [ CallCFunction
0x7fff7f5fe089   309  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x7fff7f5fe090   310  40f6c40f             testb rsp,0xf
0x7fff7f5fe094   314  7401                 jz 0x7fff7f5fe097  (FastNewClosure)
0x7fff7f5fe096   316  cc                   int3l
                        ]
0x7fff7f5fe097   317  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x7fff7f5fe09e   31e  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x7fff7f5fe0a5   325  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x7fff7f5fe0ac   32c  ffd0                 call rax
0x7fff7f5fe0ae   32e  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x7fff7f5fe0b9   339  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x7fff7f5fe0bd   33d  488b4dd8             REX.W movq rcx,[rbp-0x28]
                    [ DecompressAnyTagged
0x7fff7f5fe0c1   341  8b7913               movl rdi,[rcx+0x13]
0x7fff7f5fe0c4   344  4903fe               REX.W addq rdi,r14
                    ]
                    [ PrepareCallCFunction
0x7fff7f5fe0c7   347  4989e2               REX.W movq r10,rsp
0x7fff7f5fe0ca   34a  4883ec08             REX.W subq rsp,0x8
0x7fff7f5fe0ce   34e  4883e4f0             REX.W andq rsp,0xf0
0x7fff7f5fe0d2   352  4c891424             REX.W movq [rsp],r10
                    ]
0x7fff7f5fe0d6   356  48897dd8             REX.W movq [rbp-0x28],rdi
0x7fff7f5fe0da   35a  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe0e1   361  8b524f               movl rdx,[rdx+0x4f]
0x7fff7f5fe0e4   364  4903d6               REX.W addq rdx,r14
                    ]
0x7fff7f5fe0e7   367  bef8000000           movl rsi,0xf8
                    [ CallCFunction
0x7fff7f5fe0ec   36c  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x7fff7f5fe0f3   373  40f6c40f             testb rsp,0xf
0x7fff7f5fe0f7   377  7401                 jz 0x7fff7f5fe0fa  (FastNewClosure)
0x7fff7f5fe0f9   379  cc                   int3l
                        ]
0x7fff7f5fe0fa   37a  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x7fff7f5fe101   381  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x7fff7f5fe108   388  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x7fff7f5fe10f   38f  ffd0                 call rax
0x7fff7f5fe111   391  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x7fff7f5fe11c   39c  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
                  [ Assert: TaggedIsNotSmi(reference.object)
0x7fff7f5fe120   3a0  f645d801             testb [rbp-0x28],0x1
0x7fff7f5fe124   3a4  0f84ac020000         jz 0x7fff7f5fe3d6  (FastNewClosure)
                  -- B11 start --
0x7fff7f5fe12a   3aa  488b4dd8             REX.W movq rcx,[rbp-0x28]
                    [ DecompressTaggedSigned
0x7fff7f5fe12e   3ae  8b7903               movl rdi,[rcx+0x3]
                    ]
                  ] Assert
                    [ PrepareCallCFunction
0x7fff7f5fe131   3b1  4989e2               REX.W movq r10,rsp
0x7fff7f5fe134   3b4  4883ec08             REX.W subq rsp,0x8
0x7fff7f5fe138   3b8  4883e4f0             REX.W andq rsp,0xf0
0x7fff7f5fe13c   3bc  4c891424             REX.W movq [rsp],r10
                    ]
0x7fff7f5fe140   3c0  48897dc8             REX.W movq [rbp-0x38],rdi
0x7fff7f5fe144   3c4  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe14b   3cb  8b520f               movl rdx,[rdx+0xf]
0x7fff7f5fe14e   3ce  4903d6               REX.W addq rdx,r14
                    ]
0x7fff7f5fe151   3d1  be02000000           movl rsi,0x2
                    [ CallCFunction
0x7fff7f5fe156   3d6  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x7fff7f5fe15d   3dd  40f6c40f             testb rsp,0xf
0x7fff7f5fe161   3e1  7401                 jz 0x7fff7f5fe164  (FastNewClosure)
0x7fff7f5fe163   3e3  cc                   int3l
                        ]
0x7fff7f5fe164   3e4  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x7fff7f5fe16b   3eb  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x7fff7f5fe172   3f2  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x7fff7f5fe179   3f9  ffd0                 call rax
0x7fff7f5fe17b   3fb  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x7fff7f5fe186   406  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x7fff7f5fe18a   40a  48634dc8             REX.W movsxlq rcx,[rbp-0x38]
0x7fff7f5fe18e   40e  48d1f9               REX.W sarq rcx, 1
0x7fff7f5fe191   411  4c8b45d0             REX.W movq r8,[rbp-0x30]
0x7fff7f5fe195   415  4c3bc1               REX.W cmpq r8,rcx
0x7fff7f5fe198   418  7225                 jc 0x7fff7f5fe1bf  (FastNewClosure)
                  -- B12 start --
0x7fff7f5fe19a   41a  498b8d20180000       REX.W movq rcx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe1a1   421  8b8993000000         movl rcx,[rcx+0x93]
0x7fff7f5fe1a7   427  4903ce               REX.W addq rcx,r14
                    ]
0x7fff7f5fe1aa   42a  51                   push rcx
0x7fff7f5fe1ab   42b  498b9d583e0000       REX.W movq rbx,[r13+0x3e58] (external reference (Runtime::GlobalPrint))
0x7fff7f5fe1b2   432  b801000000           movl rax,0x1
0x7fff7f5fe1b7   437  33f6                 xorl rsi,rsi
0x7fff7f5fe1b9   439  e882a73c00           call 0x7fff7f9c8940  (CEntry_Return1_DontSaveFPRegs_ArgvOnStack_NoBuiltinExit)
0x7fff7f5fe1be   43e  cc                   int3l
                  -- B13 start --
0x7fff7f5fe1bf   43f  488b4dd8             REX.W movq rcx,[rbp-0x28]
                    [ DecompressAnyTagged
0x7fff7f5fe1c3   443  428b7c8107           movl rdi,[rcx+r8*4+0x7]
0x7fff7f5fe1c8   448  4903fe               REX.W addq rdi,r14
                    ]
                  [ Assert: TaggedIsNotSmi(reference.object)
                  ] Assert
                    [ PrepareCallCFunction
0x7fff7f5fe1cb   44b  4989e2               REX.W movq r10,rsp
0x7fff7f5fe1ce   44e  4883ec08             REX.W subq rsp,0x8
0x7fff7f5fe1d2   452  4883e4f0             REX.W andq rsp,0xf0
0x7fff7f5fe1d6   456  4c891424             REX.W movq [rsp],r10
                    ]
0x7fff7f5fe1da   45a  48897dd8             REX.W movq [rbp-0x28],rdi
0x7fff7f5fe1de   45e  33f6                 xorl rsi,rsi
0x7fff7f5fe1e0   460  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe1e7   467  8b520f               movl rdx,[rdx+0xf]
0x7fff7f5fe1ea   46a  4903d6               REX.W addq rdx,r14
                    ]
                    [ CallCFunction
0x7fff7f5fe1ed   46d  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x7fff7f5fe1f4   474  40f6c40f             testb rsp,0xf
0x7fff7f5fe1f8   478  7401                 jz 0x7fff7f5fe1fb  (FastNewClosure)
0x7fff7f5fe1fa   47a  cc                   int3l
                        ]
0x7fff7f5fe1fb   47b  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x7fff7f5fe202   482  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x7fff7f5fe209   489  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x7fff7f5fe210   490  ffd0                 call rax
0x7fff7f5fe212   492  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x7fff7f5fe21d   49d  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
                    [ PrepareCallCFunction
0x7fff7f5fe221   4a1  4989e2               REX.W movq r10,rsp
0x7fff7f5fe224   4a4  4883ec08             REX.W subq rsp,0x8
0x7fff7f5fe228   4a8  4883e4f0             REX.W andq rsp,0xf0
0x7fff7f5fe22c   4ac  4c891424             REX.W movq [rsp],r10
                    ]
0x7fff7f5fe230   4b0  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe237   4b7  8b92bf040000         movl rdx,[rdx+0x4bf]
0x7fff7f5fe23d   4bd  4903d6               REX.W addq rdx,r14
                    ]
0x7fff7f5fe240   4c0  488b7dd8             REX.W movq rdi,[rbp-0x28]
0x7fff7f5fe244   4c4  bee8000000           movl rsi,0xe8
                    [ CallCFunction
0x7fff7f5fe249   4c9  498b85581a0000       REX.W movq rax,[r13+0x1a58] (external reference (check_object_type))
                      [ CallCFunction
                        [ CheckStackAlignment
0x7fff7f5fe250   4d0  40f6c40f             testb rsp,0xf
0x7fff7f5fe254   4d4  7401                 jz 0x7fff7f5fe257  (FastNewClosure)
0x7fff7f5fe256   4d6  cc                   int3l
                        ]
0x7fff7f5fe257   4d7  4c8d1500000000       REX.W leaq r10,[rip+0x0]
0x7fff7f5fe25e   4de  4d8995d8000000       REX.W movq [r13+0xd8] (external value (IsolateData::fast_c_call_caller_pc_address)),r10
0x7fff7f5fe265   4e5  4989add0000000       REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),rbp
0x7fff7f5fe26c   4ec  ffd0                 call rax
0x7fff7f5fe26e   4ee  49c785d000000000000000 REX.W movq [r13+0xd0] (external value (IsolateData::fast_c_call_caller_fp_address)),0x0
0x7fff7f5fe279   4f9  488b2424             REX.W movq rsp,[rsp]
                      ]
                    ]
0x7fff7f5fe27d   4fd  488b4dd8             REX.W movq rcx,[rbp-0x28]
0x7fff7f5fe281   501  440fb64103           movzxbl r8,[rcx+0x3]
                    [ AssertZeroExtended
0x7fff7f5fe286   506  4c8b1594fdffff       REX.W movq r10,[rip+0xfffffd94]
0x7fff7f5fe28d   50d  4d3bd0               REX.W cmpq r10,r8
0x7fff7f5fe290   510  770b                 ja 0x7fff7f5fe29d  (FastNewClosure)
                      [ Abort
                  Abort message: 
                  32 bit value in register is not zero-extended
0x7fff7f5fe292   512  ba02000000           movl rdx,0x2
0x7fff7f5fe297   517  e8247a1500           call 0x7fff7f755cc0  (Abort)
0x7fff7f5fe29c   51c  cc                   int3l
                      ]
                    ]
                  Allocate
                  [ Assert: IsRegularHeapObjectSize(size_in_bytes)
0x7fff7f5fe29d   51d  4a8d148500000000     REX.W leaq rdx,[r8*4+0x0]
0x7fff7f5fe2a5   525  4881fa00000200       REX.W cmpq rdx,0x20000
0x7fff7f5fe2ac   52c  0f8738010000         ja 0x7fff7f5fe3ea  (FastNewClosure)
                  -- B15 start --
0x7fff7f5fe2b2   532  4d8b85f8c90000       REX.W movq r8,[r13+0xc9f8] (external value (Heap::NewSpaceAllocationTopAddress()))
                  ] Assert
0x7fff7f5fe2b9   539  4e8d0c02             REX.W leaq r9,[rdx+r8*1]
0x7fff7f5fe2bd   53d  4d398d00ca0000       REX.W cmpq [r13+0xca00] (external value (Heap::NewSpaceAllocationLimitAddress())),r9
0x7fff7f5fe2c4   544  0f8634010000         jna 0x7fff7f5fe3fe  (FastNewClosure)
                  -- B17 start --
0x7fff7f5fe2ca   54a  4d898df8c90000       REX.W movq [r13+0xc9f8] (external value (Heap::NewSpaceAllocationTopAddress())),r9
0x7fff7f5fe2d1   551  4983c001             REX.W addq r8,0x1
                  -- B18 start --
0x7fff7f5fe2d5   555  418948ff             movl [r8-0x1],rcx
                  [ Assert: IsClearWord32<Map::Bits3::ConstructionCounterBits>( LoadMapBitField3(map))
0x7fff7f5fe2d9   559  f7410b000000e0       testl [rcx+0xb],0xe0000000
0x7fff7f5fe2e0   560  0f8548010000         jnz 0x7fff7f5fe42e  (FastNewClosure)
                  -- B19 start --
                  ] Assert
                  [ Assert: TaggedIsNotSmi(object)
0x7fff7f5fe2e6   566  41f6c001             testb r8,0x1
0x7fff7f5fe2ea   56a  0f8427010000         jz 0x7fff7f5fe417  (FastNewClosure)
                  -- B21 start --
                  ] Assert
0x7fff7f5fe2f0   570  4c8d4aff             REX.W leaq r9,[rdx-0x1]
-> here
0x7fff7f5fe2f4   574  4983f91b             REX.W cmpq r9,0x1b
0x7fff7f5fe2f8   578  7415                 jz 0x7fff7f5fe30f  (FastNewClosure)
                  -- B22 start --
0x7fff7f5fe2fa   57a  4d8b9d30010000       REX.W movq r11,[r13+0x130] (root (undefined_value))
                  -- B24 start (in loop 23) --
                  -- B23 start (loop up to 25) --
0x7fff7f5fe301   581  4983e904             REX.W subq r9,0x4
0x7fff7f5fe305   585  47891c01             movl [r9+r8*1],r11
0x7fff7f5fe309   589  4983f91b             REX.W cmpq r9,0x1b
0x7fff7f5fe30d   58d  75f2                 jnz 0x7fff7f5fe301  (FastNewClosure)
                  -- B25 start --
                  -- B26 start --
                  -- B27 start --
0x7fff7f5fe30f   58f  4d8b8df8010000       REX.W movq r9,[r13+0x1f8] (root (empty_fixed_array))
0x7fff7f5fe316   596  45894803             movl [r8+0x3],r9
0x7fff7f5fe31a   59a  45894807             movl [r8+0x7],r9
0x7fff7f5fe31e   59e  f6410980             testb [rcx+0x9],0x80
0x7fff7f5fe322   5a2  740b                 jz 0x7fff7f5fe32f  (FastNewClosure)
                  -- B28 start --
                  -- B29 start --
0x7fff7f5fe324   5a4  498b8d38010000       REX.W movq rcx,[r13+0x138] (root (the_hole_value))
0x7fff7f5fe32b   5ab  4189481b             movl [r8+0x1b],rcx
                  -- B30 start (deconstruct frame) --
0x7fff7f5fe32f   5af  488b4de0             REX.W movq rcx,[rbp-0x20]
0x7fff7f5fe333   5b3  41894813             movl [r8+0x13],rcx
0x7fff7f5fe337   5b7  488b4de8             REX.W movq rcx,[rbp-0x18]
0x7fff7f5fe33b   5bb  4189480b             movl [r8+0xb],rcx
0x7fff7f5fe33f   5bf  488b4df0             REX.W movq rcx,[rbp-0x10]
0x7fff7f5fe343   5c3  4189480f             movl [r8+0xf],rcx
0x7fff7f5fe347   5c7  498b8de88a0000       REX.W movq rcx,[r13+0x8ae8] (builtin (CompileLazy))
0x7fff7f5fe34e   5ce  41894817             movl [r8+0x17],rcx
0x7fff7f5fe352   5d2  498bc0               REX.W movq rax,r8
0x7fff7f5fe355   5d5  488be5               REX.W movq rsp,rbp
0x7fff7f5fe358   5d8  5d                   pop rbp
0x7fff7f5fe359   5d9  c3                   retl
                  -- B32 start (no frame) --
                  -- B3 start (deferred) --
0x7fff7f5fe35a   5da  4d8b8520180000       REX.W movq r8,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe361   5e1  458b80c3040000       movl r8,[r8+0x4c3]
0x7fff7f5fe368   5e8  4d03c6               REX.W addq r8,r14
                    ]
0x7fff7f5fe36b   5eb  4150                 push r8
0x7fff7f5fe36d   5ed  51                   push rcx
0x7fff7f5fe36e   5ee  498b9dd03f0000       REX.W movq rbx,[r13+0x3fd0] (external reference (Runtime::PrintWithNameForAssert))
0x7fff7f5fe375   5f5  b802000000           movl rax,0x2
0x7fff7f5fe37a   5fa  33f6                 xorl rsi,rsi
0x7fff7f5fe37c   5fc  e8bfa53c00           call 0x7fff7f9c8940  (CEntry_Return1_DontSaveFPRegs_ArgvOnStack_NoBuiltinExit)
0x7fff7f5fe381   601  498b8d20180000       REX.W movq rcx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe388   608  8b89c7040000         movl rcx,[rcx+0x4c7]
0x7fff7f5fe38e   60e  4903ce               REX.W addq rcx,r14
                    ]
0x7fff7f5fe391   611  51                   push rcx
0x7fff7f5fe392   612  ff75e0               push [rbp-0x20]
0x7fff7f5fe395   615  498b9dd03f0000       REX.W movq rbx,[r13+0x3fd0] (external reference (Runtime::PrintWithNameForAssert))
0x7fff7f5fe39c   61c  b802000000           movl rax,0x2
0x7fff7f5fe3a1   621  33f6                 xorl rsi,rsi
0x7fff7f5fe3a3   623  e898a53c00           call 0x7fff7f9c8940  (CEntry_Return1_DontSaveFPRegs_ArgvOnStack_NoBuiltinExit)
0x7fff7f5fe3a8   628  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe3af   62f  8b92cb040000         movl rdx,[rdx+0x4cb]
0x7fff7f5fe3b5   635  4903d6               REX.W addq rdx,r14
                    ]
                    [ Frame: NO_FRAME_TYPE
0x7fff7f5fe3b8   638  e8c3791500           call 0x7fff7f755d80  (AbortCSADcheck)
                    ]
0x7fff7f5fe3bd   63d  cc                   int3l
0x7fff7f5fe3be   63e  cc                   int3l
                  -- B8 start (deferred) --
0x7fff7f5fe3bf   63f  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe3c6   646  8b92cf040000         movl rdx,[rdx+0x4cf]
0x7fff7f5fe3cc   64c  4903d6               REX.W addq rdx,r14
                    ]
                    [ Frame: NO_FRAME_TYPE
0x7fff7f5fe3cf   64f  e8ac791500           call 0x7fff7f755d80  (AbortCSADcheck)
                    ]
0x7fff7f5fe3d4   654  cc                   int3l
0x7fff7f5fe3d5   655  cc                   int3l
                  -- B10 start (deferred) --
0x7fff7f5fe3d6   656  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe3dd   65d  8b5213               movl rdx,[rdx+0x13]
0x7fff7f5fe3e0   660  4903d6               REX.W addq rdx,r14
                    ]
                    [ Frame: NO_FRAME_TYPE
0x7fff7f5fe3e3   663  e898791500           call 0x7fff7f755d80  (AbortCSADcheck)
                    ]
0x7fff7f5fe3e8   668  cc                   int3l
0x7fff7f5fe3e9   669  cc                   int3l
                  -- B14 start (deferred) --
0x7fff7f5fe3ea   66a  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe3f1   671  8b5263               movl rdx,[rdx+0x63]
0x7fff7f5fe3f4   674  4903d6               REX.W addq rdx,r14
                    ]
                    [ Frame: NO_FRAME_TYPE
0x7fff7f5fe3f7   677  e884791500           call 0x7fff7f755d80  (AbortCSADcheck)
                    ]
0x7fff7f5fe3fc   67c  cc                   int3l
0x7fff7f5fe3fd   67d  cc                   int3l
                  -- B16 start (deferred) --
0x7fff7f5fe3fe   67e  488955d0             REX.W movq [rbp-0x30],rdx
0x7fff7f5fe402   682  e879c70000           call 0x7fff7f60ab80  (AllocateRegularInYoungGeneration)
0x7fff7f5fe407   687  4c8bc0               REX.W movq r8,rax
0x7fff7f5fe40a   68a  488b4dd8             REX.W movq rcx,[rbp-0x28]
0x7fff7f5fe40e   68e  488b55d0             REX.W movq rdx,[rbp-0x30]
0x7fff7f5fe412   692  e9befeffff           jmp 0x7fff7f5fe2d5  (FastNewClosure)
                  -- B20 start (deferred) --
0x7fff7f5fe417   697  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe41e   69e  8b929b040000         movl rdx,[rdx+0x49b]
0x7fff7f5fe424   6a4  4903d6               REX.W addq rdx,r14
                    ]
                    [ Frame: NO_FRAME_TYPE
0x7fff7f5fe427   6a7  e854791500           call 0x7fff7f755d80  (AbortCSADcheck)
                    ]
0x7fff7f5fe42c   6ac  cc                   int3l
0x7fff7f5fe42d   6ad  cc                   int3l
                  -- B31 start (deferred) --
0x7fff7f5fe42e   6ae  498b9520180000       REX.W movq rdx,[r13+0x1820] (root (builtins_constants_table))
                    [ DecompressTaggedPointer
0x7fff7f5fe435   6b5  8b92d3040000         movl rdx,[rdx+0x4d3]
0x7fff7f5fe43b   6bb  4903d6               REX.W addq rdx,r14
                    ]
                    [ Frame: NO_FRAME_TYPE
0x7fff7f5fe43e   6be  e83d791500           call 0x7fff7f755d80  (AbortCSADcheck)
                    ]
0x7fff7f5fe443   6c3  cc                   int3l
0x7fff7f5fe444   6c4  cc                   int3l
0x7fff7f5fe445   6c5  90                   nop
0x7fff7f5fe446   6c6  6690                 nop