// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/bigint/bigint-internal.h"

namespace v8 {
namespace bigint {

ProcImpl::ProcImpl(Platform* platform) : platform_(platform) {}

ProcImpl::~ProcImpl() { delete platform_; }

Status ProcImpl::get_and_clear_status() {
  Status result = status_;
  status_ = Status::kOk;
  return result;
}

BigIntProcessor* BigIntProcessor::New(Platform* platform) {
  ProcImpl* impl = new ProcImpl(platform);
  return static_cast<BigIntProcessor*>(impl);
}

void BigIntProcessor::Destroy() { delete static_cast<ProcImpl*>(this); }

void ProcImpl::Multiply(RWDigits Z, Digits X, Digits Y) {
  X.Normalize();
  Y.Normalize();
  if (X.len() == 0 || Y.len() == 0) return Z.Clear();
  if (X.len() < Y.len()) std::swap(X, Y);
  if (Y.len() == 1) return MultiplySingle(Z, X, Y[0]);
  if (Y.len() < kKaratsubaThreshold) return MultiplySchoolbook(Z, X, Y);
  return MultiplyKaratsuba(Z, X, Y);
}

Status BigIntProcessor::Multiply(RWDigits Z, Digits X, Digits Y) {
  ProcImpl* impl = static_cast<ProcImpl*>(this);
  impl->Multiply(Z, X, Y);
  return impl->get_and_clear_status();
}

}  // namespace bigint
}  // namespace v8
