// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <cmath>
#include <iostream>
#include <limits>
#include <memory>

#include "src/ast/ast-value-factory.h"
#include "src/ast/ast.h"
#include "src/ast/scopes.h"
#include "src/common/assert-scope.h"
#include "src/handles/handles-inl.h"
#include "src/heap/off-thread-factory.h"
#include "src/objects/script.h"
#include "src/objects/shared-function-info.h"
#include "src/parsing/parse-info.h"
#include "src/parsing/parser.h"
#include "src/parsing/rewriter.h"
#include "src/parsing/scanner-character-streams.h"
#include "src/parsing/scanner.h"
#include "src/strings/unicode-inl.h"
#include "src/utils/utils.h"
#include "test/unittests/test-utils.h"

namespace v8 {
namespace internal {

namespace {

std::vector<uint16_t> DecodeUtf8(const std::string& string) {
  auto utf8_data =
      Vector<const uint8_t>::cast(VectorOf(string.data(), string.length()));
  Utf8Decoder decoder(utf8_data);

  std::vector<uint16_t> utf16(decoder.utf16_length());
  decoder.Decode(&utf16[0], utf8_data);

  return utf16;
}

}  // namespace

class OffThreadFactoryTest : public TestWithIsolateAndZone {
 public:
  OffThreadFactoryTest()
      : TestWithIsolateAndZone(),
        parse_info_(isolate()),
        off_thread_factory_(isolate(),
                            parse_info_.GetOrCreateAstValueFactory()) {}

  FunctionLiteral* ParseProgram(const char* source) {
    auto utf16_source = DecodeUtf8(source);

    parse_info_.set_character_stream(
        ScannerStream::ForTesting(utf16_source.data(), utf16_source.size()));
    parse_info_.set_toplevel();
    parse_info_.set_allow_lazy_parsing();

    {
      DisallowHeapAllocation no_allocation;
      DisallowHandleAllocation no_handles;
      DisallowHeapAccess no_heap_access;

      Parser parser(parse_info());
      parser.InitializeEmptyScopeChain(parse_info());
      parser.ParseOnBackground(parse_info());

      CHECK(DeclarationScope::Analyze(parse_info()));
    }

    // TODO(leszeks): Remove this once AllocateScopeInfos works with the
    // off-thread heap.
    parse_info()->ast_value_factory()->Internalize(isolate());

    // TODO(leszeks): Allocate on the off-thread heap.
    Handle<String> source_string =
        factory()->NewStringFromUtf8(CStrVector(source)).ToHandleChecked();
    parse_info_.CreateScript(isolate(), source_string, ScriptOriginOptions());

    // TODO(leszeks): Allocate on the off-thread heap.
    DeclarationScope::AllocateScopeInfos(parse_info(), isolate());

    // Create the SFI list on the script so that SFI SetScript works.
    // TODO(leszeks): Allocate on the off-thread heap.
    Handle<WeakFixedArray> infos(isolate()->factory()->NewWeakFixedArray(
        parse_info()->max_function_literal_id() + 1));
    parse_info()->script()->set_shared_function_infos(*infos);

    return parse_info()->literal();
  }

  ParseInfo* parse_info() { return &parse_info_; }

  Handle<Script> script() { return parse_info_.script(); }

  OffThreadFactory* off_thread_factory() { return &off_thread_factory_; }

 private:
  ParseInfo parse_info_;
  OffThreadFactory off_thread_factory_;
};

TEST_F(OffThreadFactoryTest, EmptyScript) {
  FunctionLiteral* program = ParseProgram("");

  SharedFunctionInfo shared =
      off_thread_factory()->NewSharedFunctionInfoForLiteral(program, *script(),
                                                            true);

  Handle<SharedFunctionInfo> root_sfi = handle(shared, isolate());
  off_thread_factory()->Publish(isolate());

  EXPECT_EQ(root_sfi->function_literal_id(), 0);
}

TEST_F(OffThreadFactoryTest, LazyFunction) {
  FunctionLiteral* program = ParseProgram("function lazy() {}");
  FunctionLiteral* lazy = program->scope()
                              ->declarations()
                              ->AtForTest(0)
                              ->AsFunctionDeclaration()
                              ->fun();

  SharedFunctionInfo shared =
      off_thread_factory()->NewSharedFunctionInfoForLiteral(lazy, *script(),
                                                            true);

  Handle<SharedFunctionInfo> lazy_sfi = handle(shared, isolate());
  off_thread_factory()->Publish(isolate());

  EXPECT_EQ(lazy_sfi->function_literal_id(), 1);
  EXPECT_TRUE(lazy_sfi->Name().IsOneByteEqualTo(CStrVector("lazy")));
  EXPECT_FALSE(lazy_sfi->is_compiled());
  EXPECT_TRUE(lazy_sfi->HasUncompiledDataWithoutPreparseData());
}

TEST_F(OffThreadFactoryTest, EagerFunction) {
  FunctionLiteral* program = ParseProgram("(function eager() {})");
  FunctionLiteral* eager = program->body()
                               ->at(0)
                               ->AsExpressionStatement()
                               ->expression()
                               ->AsFunctionLiteral();

  SharedFunctionInfo shared =
      off_thread_factory()->NewSharedFunctionInfoForLiteral(eager, *script(),
                                                            true);

  Handle<SharedFunctionInfo> eager_sfi = handle(shared, isolate());
  off_thread_factory()->Publish(isolate());

  EXPECT_EQ(eager_sfi->function_literal_id(), 1);
  EXPECT_TRUE(eager_sfi->Name().IsOneByteEqualTo(CStrVector("eager")));
  EXPECT_FALSE(eager_sfi->HasUncompiledData());
  // TODO(leszeks): Allocate bytecode and enable these checks.
  // EXPECT_TRUE(eager_sfi->is_compiled());
  // EXPECT_TRUE(eager_sfi->HasBytecodeArray());
}

TEST_F(OffThreadFactoryTest, ImplicitNameFunction) {
  FunctionLiteral* program = ParseProgram("let implicit_name = function() {}");
  FunctionLiteral* implicit_name = program->body()
                                       ->at(0)
                                       ->AsBlock()
                                       ->statements()
                                       ->at(0)
                                       ->AsExpressionStatement()
                                       ->expression()
                                       ->AsAssignment()
                                       ->value()
                                       ->AsFunctionLiteral();

  SharedFunctionInfo shared =
      off_thread_factory()->NewSharedFunctionInfoForLiteral(implicit_name,
                                                            *script(), true);

  Handle<SharedFunctionInfo> implicit_name_sfi = handle(shared, isolate());
  off_thread_factory()->Publish(isolate());

  EXPECT_EQ(implicit_name_sfi->function_literal_id(), 1);
  EXPECT_TRUE(
      implicit_name_sfi->Name().IsOneByteEqualTo(CStrVector("implicit_name")));
}

}  // namespace internal
}  // namespace v8
