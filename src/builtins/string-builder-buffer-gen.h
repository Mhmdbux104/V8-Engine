// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_STRING_BUILDER_BUFFER_GEN_H_
#define V8_BUILTINS_STRING_BUILDER_BUFFER_GEN_H_

#include "src/codegen/code-stub-assembler.h"
#include "src/objects/string-builder-buffer.h"

namespace v8 {
namespace internal {

#include "src/codegen/define-code-stub-assembler-macros.inc"

// TODO: Disallow construction from another FatNode of the same type.
template <class T>
class FatTNode : public TNode<T> {
 public:
  FatTNode(compiler::CodeAssemblerState* state, TNode<T> tnode)
      : TNode<T>(tnode), tnode_(tnode), state_(state) {}
  FatTNode(FatTNode<T>& that)
      : TNode<T>(that), tnode_(that.tnode_), state_(that.state_) {}
  FatTNode() : tnode_(), state_(nullptr) {}

  FatTNode<T>& operator=(FatTNode<T> that) {
    TNode<T>::operator=(that);
    tnode_ = that.tnode_;
    state_ = that.state_;
    return *this;
  }
  operator TNode<T>() const { return tnode_; }
  TNode<T> tnode() const { return tnode_; }

  compiler::CodeAssemblerState* state() const { return state_; }
  CodeStubAssembler csa() const { return CodeStubAssembler(state_); }

 private:
  TNode<T> tnode_;  // TODO: Remove.
  compiler::CodeAssemblerState* state_;
};

template <class T>
static FatTNode<T> ToFNode(compiler::CodeAssemblerState* state,
                           TNode<T> tnode) {
  return FatTNode<T>(state, tnode);
}
template <class T>
static FatTNode<T> F(compiler::CodeAssemblerState* state, TNode<T> tnode) {
  return ToFNode(state, tnode);
}

template <class T>
using FNode = FatTNode<T>;

inline FNode<Uint32T> operator+(const FNode<Uint32T>& l,
                                const FNode<Uint32T>& r) {
  return F(l.state(), l.csa().Uint32Add(l, r));
}
inline FNode<Uint32T> operator-(const FNode<Uint32T>& l,
                                const FNode<Uint32T>& r) {
  return F(l.state(), l.csa().Uint32Sub(l, r));
}
inline FNode<Uint32T> operator&(const FNode<Uint32T>& l,
                                const FNode<Uint32T>& r) {
  return F(l.state(), l.csa().Word32And(l, r));
}
inline FNode<BoolT> operator<(const FNode<Uint32T>& l,
                              const FNode<Uint32T>& r) {
  return F(l.state(), l.csa().Uint32LessThan(l, r));
}
inline FNode<BoolT> operator<=(const FNode<Uint32T>& l,
                               const FNode<Uint32T>& r) {
  return F(l.state(), l.csa().Uint32LessThanOrEqual(l, r));
}

class SBufferAssembler : public CodeStubAssembler {
 public:
  explicit SBufferAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}
  TNode<SBufferT> New(TNode<Uint32T> length, TNode<Uint32T> capacity,
                      TNode<Uint32T> start_index, TNode<Uint32T> end_index);

  FNode<Uint32T> LoadStartIndex(TNode<SBufferT> buffer);
  FNode<Uint32T> LoadEndIndex(TNode<SBufferT> buffer);
  FNode<Uint32T> LoadIndexMask(TNode<SBufferT> buffer);
  FNode<Uint32T> LoadCapacity(TNode<SBufferT> buffer);
  void StoreStartIndex(TNode<SBufferT> buffer, TNode<Uint32T> v);
  void StoreEndIndex(TNode<SBufferT> buffer, TNode<Uint32T> v);
  void StoreIndexMask(TNode<SBufferT> buffer, TNode<Uint32T> v);

  TNode<Uint32T> GrowthStrategy(TNode<Uint32T> current_capacity,
                                TNode<Uint32T> data_byte_length);

  FNode<Uint32T> BufferLength(FNode<SBufferT> buffer,
                              FNode<Uint32T> start_index,
                              FNode<Uint32T> end_index,
                              FNode<Uint32T> capacity);
  FNode<BoolT> IsAppendableAt(FNode<SBufferT> buffer, FNode<Uint32T> index,
                              FNode<Uint32T> length,
                              FNode<Uint32T> current_start_index,
                              FNode<Uint32T> current_end_index);
  FNode<Uint32T> Append(FNode<SBufferT> buffer, FNode<String> s,
                        FNode<Uint32T> s_length,
                        FNode<Uint32T> current_end_index);
  FNode<BoolT> IsPrependableAt(FNode<SBufferT> buffer, FNode<Uint32T> index,
                               FNode<Uint32T> length,
                               FNode<Uint32T> current_start_index,
                               FNode<Uint32T> current_end_index);
  FNode<Uint32T> Prepend(FNode<SBufferT> buffer, FNode<String> s,
                         FNode<Uint32T> s_length,
                         FNode<Uint32T> current_start_index);

  TNode<RawPtrT> PointerToChars(TNode<SBufferT> buffer);
  TNode<RawPtrT> PointerToCharsAt(TNode<SBufferT> buffer, TNode<Uint32T> i);

  template <class... TArgs>
  void PrintIfTracing(TArgs... args) {
    PrintIfFlag(ExternalReference::address_of_v8_flags_trace_string_builder(),
                args...);
  }
};

class StringBuilderBufferAssembler : public CodeStubAssembler {
 public:
  explicit StringBuilderBufferAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state), sbasm_(state) {}

  using Encoding = StringBuilderBuffer::Encoding;
  using Structure = StringBuilderBuffer::Structure;

  SBufferAssembler* sbasm() { return &sbasm_; }

  // TODO:: Common naming in C++ (StringAdd).
  TNode<StringBuilderBuffer> Concat(TNode<String> l, TNode<String> r,
                                    TNode<Uint32T> length, Encoding encoding);
  TNode<StringBuilderBuffer> Concat_AppendOrGrow(TNode<StringBuilderBuffer> l,
                                                 TNode<String> r,
                                                 TNode<Uint32T> length,
                                                 Encoding encoding);
  TNode<StringBuilderBuffer> Concat_PrependOrGrow(TNode<String> l,
                                                  TNode<StringBuilderBuffer> r,
                                                  TNode<Uint32T> length,
                                                  Encoding encoding);
  TNode<StringBuilderBuffer> Concat_Create(TNode<String> l, TNode<String> r,
                                           TNode<Uint32T> length,
                                           Encoding encoding);

  TNode<String> Flatten(TNode<StringBuilderBuffer> builder);

  TNode<BoolT> IsFlat(TNode<StringBuilderBuffer> builder) {
    static_assert(!StringBuilderBuffer::kSupportsTwoByte);
    return IsStringBuilderBufferDirectMap(LoadMap(builder));
  }

  FNode<Uint32T> LoadStartIndex(TNode<StringBuilderBuffer> builder);
  FNode<Uint32T> LoadEndIndex(TNode<StringBuilderBuffer> builder);
  FNode<SBufferT> LoadBuffer(TNode<StringBuilderBuffer> builder);
  void StoreStartIndex(TNode<StringBuilderBuffer> builder, TNode<Uint32T> v);
  void StoreEndIndex(TNode<StringBuilderBuffer> builder, TNode<Uint32T> v);
  void StoreBuffer(TNode<StringBuilderBuffer> builder, TNode<SBufferT> v);

  TNode<RawPtrT> PointerToCharsAt(TNode<StringBuilderBuffer> builder,
                                  TNode<Uint32T> i) {
    return sbasm()->PointerToCharsAt(LoadBuffer(builder), i);
  }

  TNode<BoolT> RegionIsContiguous(TNode<Uint32T> start_index,
                                  TNode<Uint32T> end_index);

  // Low-level:
  TNode<StringBuilderBuffer> New(TNode<SBufferT> buffer, TNode<Uint32T> length,
                                 TNode<Uint32T> start_index,
                                 TNode<Uint32T> end_index, Encoding encoding,
                                 Structure structure);

  TNode<Map> MapFor(Encoding encoding, Structure structure);

  // `src` and `dst` may be non-contiguous.
  // Returns the new dst_index after copying the given range.
  FNode<Uint32T> CopyTo(FNode<SBufferT> dst, FNode<Uint32T> dst_index,
                        FNode<String> src, FNode<Uint32T> length);

  // `src` may be non-contiguous.
  void CopyTo(TNode<RawPtrT> dst, TNode<String> src, TNode<Uint32T> src_index,
              TNode<Uint32T> length);
  void CopyTo(TNode<RawPtrT> dst, TNode<StringBuilderBuffer> src,
              TNode<Uint32T> src_index, TNode<Uint32T> length);

  // Low-level copy routines.
  void CopyTo(TNode<RawPtrT> dst, TNode<RawPtrT> src, TNode<Uint32T> length);
  void CopyTo_Loop(TNode<RawPtrT> dst, TNode<RawPtrT> src,
                   TNode<Uint32T> length);
  void CopyTo_FastCCall(TNode<RawPtrT> dst, TNode<RawPtrT> src,
                        TNode<Uint32T> length);

  template <class... TArgs>
  void PrintIfTracing(TArgs... args) {
    PrintIfFlag(ExternalReference::address_of_v8_flags_trace_string_builder(),
                args...);
  }

 private:
  SBufferAssembler sbasm_;
};

// TODO: Append-only for now.
class InternalStringBuilderAssembler : private StringBuilderBufferAssembler {
 public:
  explicit InternalStringBuilderAssembler(compiler::CodeAssemblerState* state,
                                          FNode<Uint32T> reserved_length);

  void Append(FNode<String> r, FNode<Uint32T> r_length);
  void Append(FNode<String> r, FNode<Uint32T> r_index, FNode<Uint32T> r_length);

  TNode<String> ToString();

  // .. for manual loop merges:
  TVariable<Uint32T>* v0() { return &var_end_index_; }
  TVariable<Uint32T>* v1() { return &var_length_; }
  TVariable<Uint32T>* v2() { return &var_capacity_; }
  TVariable<SBufferT>* v3() { return &var_buffer_; }

 private:
  FNode<Uint32T> initial_reserved_length_;
  FNode<Uint32T> start_index_;
  TVariable<Uint32T> var_end_index_;
  TVariable<Uint32T> var_length_;
  TVariable<Uint32T> var_capacity_;
  TVariable<SBufferT> var_buffer_;
};

#include "src/codegen/undef-code-stub-assembler-macros.inc"

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_STRING_BUILDER_BUFFER_GEN_H_
