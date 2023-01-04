// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_ROOTS_STATIC_ROOTS_H_
#define V8_ROOTS_STATIC_ROOTS_H_

#include "src/common/globals.h"
#if V8_STATIC_ROOTS_BOOL

namespace v8 {
namespace internal {

struct StaticReadOnlyRootsPointerTable {
  static constexpr Tagged_t free_space_map = 0x3235;
  static constexpr Tagged_t one_pointer_filler_map = 0x38a5;
  static constexpr Tagged_t two_pointer_filler_map = 0x38cd;
  static constexpr Tagged_t uninitialized_value = 0x7b19;
  static constexpr Tagged_t undefined_value = 0x22e1;
  static constexpr Tagged_t the_hole_value = 0x22fd;
  static constexpr Tagged_t null_value = 0x22c5;
  static constexpr Tagged_t true_value = 0x3f41;
  static constexpr Tagged_t false_value = 0x3f5d;
  static constexpr Tagged_t empty_string = 0x543d;
  static constexpr Tagged_t meta_map = 0x2141;
  static constexpr Tagged_t byte_array_map = 0x31e5;
  static constexpr Tagged_t fixed_array_map = 0x2169;
  static constexpr Tagged_t fixed_cow_array_map = 0x21e1;
  static constexpr Tagged_t hash_table_map = 0x3995;
  static constexpr Tagged_t symbol_map = 0x2b7d;
  static constexpr Tagged_t one_byte_string_map = 0x2dad;
  static constexpr Tagged_t one_byte_internalized_string_map = 0x2f3d;
  static constexpr Tagged_t scope_info_map = 0x2ab5;
  static constexpr Tagged_t shared_function_info_map = 0x3d05;
  static constexpr Tagged_t code_map = 0x3825;
  static constexpr Tagged_t cell_map = 0x384d;
  static constexpr Tagged_t global_property_cell_map = 0x387d;
  static constexpr Tagged_t foreign_map = 0x2ba5;
  static constexpr Tagged_t heap_number_map = 0x2b55;
  static constexpr Tagged_t transition_array_map = 0x396d;
  static constexpr Tagged_t thin_one_byte_string_map = 0x302d;
  static constexpr Tagged_t feedback_vector_map = 0x2b2d;
  static constexpr Tagged_t empty_scope_info = 0x3f19;
  static constexpr Tagged_t empty_fixed_array = 0x22a9;
  static constexpr Tagged_t empty_descriptor_array = 0x2aa5;
  static constexpr Tagged_t arguments_marker = 0x7b51;
  static constexpr Tagged_t exception = 0x7bc9;
  static constexpr Tagged_t termination_exception = 0x7b89;
  static constexpr Tagged_t optimized_out = 0x7be5;
  static constexpr Tagged_t stale_register = 0x7c1d;
  static constexpr Tagged_t script_context_table_map = 0x3bc5;
  static constexpr Tagged_t closure_feedback_cell_array_map = 0x2b05;
  static constexpr Tagged_t feedback_metadata_map = 0x31bd;
  static constexpr Tagged_t array_list_map = 0x3b9d;
  static constexpr Tagged_t bigint_map = 0x2d5d;
  static constexpr Tagged_t object_boilerplate_description_map = 0x3bed;
  static constexpr Tagged_t bytecode_array_map = 0x320d;
  static constexpr Tagged_t code_data_container_map = 0x3d7d;
  static constexpr Tagged_t coverage_info_map = 0x3c15;
  static constexpr Tagged_t fixed_double_array_map = 0x3195;
  static constexpr Tagged_t global_dictionary_map = 0x3a85;
  static constexpr Tagged_t many_closures_cell_map = 0x3945;
  static constexpr Tagged_t mega_dom_handler_map = 0x2bcd;
  static constexpr Tagged_t module_info_map = 0x2add;
  static constexpr Tagged_t name_dictionary_map = 0x3a35;
  static constexpr Tagged_t no_closures_cell_map = 0x38f5;
  static constexpr Tagged_t number_dictionary_map = 0x3aad;
  static constexpr Tagged_t one_closure_cell_map = 0x391d;
  static constexpr Tagged_t ordered_hash_map_map = 0x39bd;
  static constexpr Tagged_t ordered_hash_set_map = 0x39e5;
  static constexpr Tagged_t name_to_index_hash_table_map = 0x3afd;
  static constexpr Tagged_t registered_symbol_table_map = 0x3b25;
  static constexpr Tagged_t ordered_name_dictionary_map = 0x3a0d;
  static constexpr Tagged_t preparse_data_map = 0x3cdd;
  static constexpr Tagged_t property_array_map = 0x325d;
  static constexpr Tagged_t accessor_info_map = 0x3c3d;
  static constexpr Tagged_t side_effect_call_handler_info_map = 0x3c65;
  static constexpr Tagged_t side_effect_free_call_handler_info_map = 0x3c8d;
  static constexpr Tagged_t next_call_side_effect_free_call_handler_info_map =
      0x3cb5;
  static constexpr Tagged_t simple_number_dictionary_map = 0x3ad5;
  static constexpr Tagged_t small_ordered_hash_map_map = 0x3285;
  static constexpr Tagged_t small_ordered_hash_set_map = 0x32ad;
  static constexpr Tagged_t small_ordered_name_dictionary_map = 0x32d5;
  static constexpr Tagged_t source_text_module_map = 0x3d2d;
  static constexpr Tagged_t swiss_name_dictionary_map = 0x3a5d;
  static constexpr Tagged_t synthetic_module_map = 0x3d55;
  static constexpr Tagged_t wasm_api_function_ref_map = 0x3da5;
  static constexpr Tagged_t wasm_capi_function_data_map = 0x3dcd;
  static constexpr Tagged_t wasm_exported_function_data_map = 0x3df5;
  static constexpr Tagged_t wasm_internal_function_map = 0x3e1d;
  static constexpr Tagged_t wasm_js_function_data_map = 0x3e45;
  static constexpr Tagged_t wasm_resume_data_map = 0x3e6d;
  static constexpr Tagged_t wasm_type_info_map = 0x3e95;
  static constexpr Tagged_t wasm_continuation_object_map = 0x3ebd;
  static constexpr Tagged_t weak_fixed_array_map = 0x2191;
  static constexpr Tagged_t weak_array_list_map = 0x21b9;
  static constexpr Tagged_t ephemeron_hash_table_map = 0x3b75;
  static constexpr Tagged_t embedder_data_array_map = 0x3b4d;
  static constexpr Tagged_t weak_cell_map = 0x3ee5;
  static constexpr Tagged_t string_map = 0x2d85;
  static constexpr Tagged_t cons_one_byte_string_map = 0x2dfd;
  static constexpr Tagged_t cons_string_map = 0x2dd5;
  static constexpr Tagged_t thin_string_map = 0x3005;
  static constexpr Tagged_t sliced_string_map = 0x2e25;
  static constexpr Tagged_t sliced_one_byte_string_map = 0x2e4d;
  static constexpr Tagged_t external_string_map = 0x2e75;
  static constexpr Tagged_t external_one_byte_string_map = 0x2e9d;
  static constexpr Tagged_t uncached_external_string_map = 0x2ec5;
  static constexpr Tagged_t internalized_string_map = 0x2f15;
  static constexpr Tagged_t external_internalized_string_map = 0x2f65;
  static constexpr Tagged_t external_one_byte_internalized_string_map = 0x2f8d;
  static constexpr Tagged_t uncached_external_internalized_string_map = 0x2fb5;
  static constexpr Tagged_t uncached_external_one_byte_internalized_string_map =
      0x2fdd;
  static constexpr Tagged_t uncached_external_one_byte_string_map = 0x2eed;
  static constexpr Tagged_t shared_one_byte_string_map = 0x307d;
  static constexpr Tagged_t shared_string_map = 0x3055;
  static constexpr Tagged_t shared_external_one_byte_string_map = 0x30cd;
  static constexpr Tagged_t shared_external_string_map = 0x30a5;
  static constexpr Tagged_t shared_uncached_external_one_byte_string_map =
      0x311d;
  static constexpr Tagged_t shared_uncached_external_string_map = 0x30f5;
  static constexpr Tagged_t shared_thin_one_byte_string_map = 0x316d;
  static constexpr Tagged_t shared_thin_string_map = 0x3145;
  static constexpr Tagged_t undefined_map = 0x2231;
  static constexpr Tagged_t the_hole_map = 0x2281;
  static constexpr Tagged_t null_map = 0x2259;
  static constexpr Tagged_t boolean_map = 0x2bf5;
  static constexpr Tagged_t uninitialized_map = 0x2c1d;
  static constexpr Tagged_t arguments_marker_map = 0x2c45;
  static constexpr Tagged_t exception_map = 0x2c6d;
  static constexpr Tagged_t termination_exception_map = 0x2c95;
  static constexpr Tagged_t optimized_out_map = 0x2cbd;
  static constexpr Tagged_t stale_register_map = 0x2ce5;
  static constexpr Tagged_t self_reference_marker_map = 0x2d0d;
  static constexpr Tagged_t basic_block_counters_marker_map = 0x2d35;
  static constexpr Tagged_t empty_enum_cache = 0x2a99;
  static constexpr Tagged_t empty_property_array = 0x3f81;
  static constexpr Tagged_t empty_byte_array = 0x3f79;
  static constexpr Tagged_t empty_object_boilerplate_description = 0x3f29;
  static constexpr Tagged_t empty_array_boilerplate_description = 0x3f35;
  static constexpr Tagged_t empty_closure_feedback_cell_array = 0x3f89;
  static constexpr Tagged_t empty_slow_element_dictionary = 0x820d;
  static constexpr Tagged_t empty_ordered_hash_map = 0x8231;
  static constexpr Tagged_t empty_ordered_hash_set = 0x8245;
  static constexpr Tagged_t empty_feedback_metadata = 0x829d;
  static constexpr Tagged_t empty_property_dictionary = 0x81c9;
  static constexpr Tagged_t empty_ordered_property_dictionary = 0x8259;
  static constexpr Tagged_t empty_swiss_property_dictionary = 0x827d;
  static constexpr Tagged_t noop_interceptor_info = 0x3f91;
  static constexpr Tagged_t empty_array_list = 0x3f0d;
  static constexpr Tagged_t empty_weak_fixed_array = 0x22b1;
  static constexpr Tagged_t empty_weak_array_list = 0x22b9;
  static constexpr Tagged_t invalid_prototype_validity_cell = 0x3875;
  static constexpr Tagged_t nan_value = 0x3fc5;
  static constexpr Tagged_t hole_nan_value = 0x3fd1;
  static constexpr Tagged_t infinity_value = 0x3fdd;
  static constexpr Tagged_t minus_zero_value = 0x3fb9;
  static constexpr Tagged_t minus_infinity_value = 0x3fe9;
  static constexpr Tagged_t max_safe_integer = 0x3ff5;
  static constexpr Tagged_t max_uint_32 = 0x4001;
  static constexpr Tagged_t smi_min_value = 0x400d;
  static constexpr Tagged_t smi_max_value_plus_one = 0x4019;
  static constexpr Tagged_t single_character_string_table = 0x4035;
  static constexpr Tagged_t self_reference_marker = 0x7c55;
  static constexpr Tagged_t basic_block_counters_marker = 0x7c95;
  static constexpr Tagged_t off_heap_trampoline_relocation_info = 0x831d;
  static constexpr Tagged_t trampoline_trivial_code_data_container = 0x22e1;
  static constexpr Tagged_t trampoline_promise_rejection_code_data_container =
      0x22e1;
  static constexpr Tagged_t global_this_binding_scope_info = 0x82a9;
  static constexpr Tagged_t empty_function_scope_info = 0x82c9;
  static constexpr Tagged_t native_scope_info = 0x82ed;
  static constexpr Tagged_t shadow_realm_scope_info = 0x8305;
  static constexpr Tagged_t empty_symbol_table = 0x81f1;
  static constexpr Tagged_t hash_seed = 0x4025;
  static constexpr Tagged_t adoptText_string = 0x5449;
  static constexpr Tagged_t approximatelySign_string = 0x5461;
  static constexpr Tagged_t baseName_string = 0x5481;
  static constexpr Tagged_t accounting_string = 0x5495;
  static constexpr Tagged_t breakType_string = 0x54ad;
  static constexpr Tagged_t calendars_string = 0x54c5;
  static constexpr Tagged_t cardinal_string = 0x54dd;
  static constexpr Tagged_t caseFirst_string = 0x54f1;
  static constexpr Tagged_t ceil_string = 0x5509;
  static constexpr Tagged_t compare_string = 0x5519;
  static constexpr Tagged_t collation_string = 0x552d;
  static constexpr Tagged_t collations_string = 0x5545;
  static constexpr Tagged_t compact_string = 0x555d;
  static constexpr Tagged_t compactDisplay_string = 0x5571;
  static constexpr Tagged_t currency_string = 0x558d;
  static constexpr Tagged_t currencyDisplay_string = 0x55a1;
  static constexpr Tagged_t currencySign_string = 0x55bd;
  static constexpr Tagged_t dateStyle_string = 0x55d5;
  static constexpr Tagged_t dateTimeField_string = 0x55ed;
  static constexpr Tagged_t dayPeriod_string = 0x5609;
  static constexpr Tagged_t daysDisplay_string = 0x5621;
  static constexpr Tagged_t decimal_string = 0x5639;
  static constexpr Tagged_t dialect_string = 0x564d;
  static constexpr Tagged_t digital_string = 0x5661;
  static constexpr Tagged_t direction_string = 0x5675;
  static constexpr Tagged_t endRange_string = 0x568d;
  static constexpr Tagged_t engineering_string = 0x56a1;
  static constexpr Tagged_t exceptZero_string = 0x56b9;
  static constexpr Tagged_t expand_string = 0x56d1;
  static constexpr Tagged_t exponentInteger_string = 0x56e5;
  static constexpr Tagged_t exponentMinusSign_string = 0x5701;
  static constexpr Tagged_t exponentSeparator_string = 0x5721;
  static constexpr Tagged_t fallback_string = 0x5741;
  static constexpr Tagged_t first_string = 0x5755;
  static constexpr Tagged_t firstDay_string = 0x5769;
  static constexpr Tagged_t floor_string = 0x577d;
  static constexpr Tagged_t format_string = 0x5791;
  static constexpr Tagged_t fraction_string = 0x57a5;
  static constexpr Tagged_t fractionalDigits_string = 0x57b9;
  static constexpr Tagged_t fractionalSecond_string = 0x57d5;
  static constexpr Tagged_t full_string = 0x57f1;
  static constexpr Tagged_t granularity_string = 0x5801;
  static constexpr Tagged_t grapheme_string = 0x5819;
  static constexpr Tagged_t group_string = 0x582d;
  static constexpr Tagged_t h11_string = 0x5841;
  static constexpr Tagged_t h12_string = 0x5851;
  static constexpr Tagged_t h23_string = 0x5861;
  static constexpr Tagged_t h24_string = 0x5871;
  static constexpr Tagged_t halfCeil_string = 0x5881;
  static constexpr Tagged_t halfEven_string = 0x5895;
  static constexpr Tagged_t halfExpand_string = 0x58a9;
  static constexpr Tagged_t halfFloor_string = 0x58c1;
  static constexpr Tagged_t halfTrunc_string = 0x58d9;
  static constexpr Tagged_t hour12_string = 0x58f1;
  static constexpr Tagged_t hourCycle_string = 0x5905;
  static constexpr Tagged_t hourCycles_string = 0x591d;
  static constexpr Tagged_t hoursDisplay_string = 0x5935;
  static constexpr Tagged_t ideo_string = 0x594d;
  static constexpr Tagged_t ignorePunctuation_string = 0x595d;
  static constexpr Tagged_t Invalid_Date_string = 0x597d;
  static constexpr Tagged_t integer_string = 0x5995;
  static constexpr Tagged_t isWordLike_string = 0x59a9;
  static constexpr Tagged_t kana_string = 0x59c1;
  static constexpr Tagged_t language_string = 0x59d1;
  static constexpr Tagged_t languageDisplay_string = 0x59e5;
  static constexpr Tagged_t lessPrecision_string = 0x5a01;
  static constexpr Tagged_t letter_string = 0x5a1d;
  static constexpr Tagged_t list_string = 0x5a31;
  static constexpr Tagged_t literal_string = 0x5a41;
  static constexpr Tagged_t locale_string = 0x5a55;
  static constexpr Tagged_t loose_string = 0x5a69;
  static constexpr Tagged_t lower_string = 0x5a7d;
  static constexpr Tagged_t ltr_string = 0x5a91;
  static constexpr Tagged_t maximumFractionDigits_string = 0x5aa1;
  static constexpr Tagged_t maximumSignificantDigits_string = 0x5ac5;
  static constexpr Tagged_t microsecondsDisplay_string = 0x5ae9;
  static constexpr Tagged_t millisecondsDisplay_string = 0x5b09;
  static constexpr Tagged_t min2_string = 0x5b29;
  static constexpr Tagged_t minimalDays_string = 0x5b39;
  static constexpr Tagged_t minimumFractionDigits_string = 0x5b51;
  static constexpr Tagged_t minimumIntegerDigits_string = 0x5b75;
  static constexpr Tagged_t minimumSignificantDigits_string = 0x5b95;
  static constexpr Tagged_t minus_0 = 0x5bb9;
  static constexpr Tagged_t minusSign_string = 0x5bc9;
  static constexpr Tagged_t minutesDisplay_string = 0x5be1;
  static constexpr Tagged_t monthsDisplay_string = 0x5bfd;
  static constexpr Tagged_t morePrecision_string = 0x5c19;
  static constexpr Tagged_t nan_string = 0x5c35;
  static constexpr Tagged_t nanosecondsDisplay_string = 0x5c45;
  static constexpr Tagged_t narrowSymbol_string = 0x5c65;
  static constexpr Tagged_t negative_string = 0x5c7d;
  static constexpr Tagged_t never_string = 0x5c91;
  static constexpr Tagged_t none_string = 0x5ca5;
  static constexpr Tagged_t notation_string = 0x5cb5;
  static constexpr Tagged_t normal_string = 0x5cc9;
  static constexpr Tagged_t numberingSystem_string = 0x5cdd;
  static constexpr Tagged_t numberingSystems_string = 0x5cf9;
  static constexpr Tagged_t numeric_string = 0x5d15;
  static constexpr Tagged_t ordinal_string = 0x5d29;
  static constexpr Tagged_t percentSign_string = 0x5d3d;
  static constexpr Tagged_t plusSign_string = 0x5d55;
  static constexpr Tagged_t quarter_string = 0x5d69;
  static constexpr Tagged_t region_string = 0x5d7d;
  static constexpr Tagged_t relatedYear_string = 0x5d91;
  static constexpr Tagged_t roundingMode_string = 0x5da9;
  static constexpr Tagged_t roundingPriority_string = 0x5dc1;
  static constexpr Tagged_t rtl_string = 0x5ddd;
  static constexpr Tagged_t scientific_string = 0x5ded;
  static constexpr Tagged_t secondsDisplay_string = 0x5e05;
  static constexpr Tagged_t segment_string = 0x5e21;
  static constexpr Tagged_t SegmentIterator_string = 0x5e35;
  static constexpr Tagged_t Segments_string = 0x5e51;
  static constexpr Tagged_t sensitivity_string = 0x5e65;
  static constexpr Tagged_t sep_string = 0x5e7d;
  static constexpr Tagged_t shared_string = 0x5e8d;
  static constexpr Tagged_t signDisplay_string = 0x5ea1;
  static constexpr Tagged_t standard_string = 0x5eb9;
  static constexpr Tagged_t startRange_string = 0x5ecd;
  static constexpr Tagged_t strict_string = 0x5ee5;
  static constexpr Tagged_t stripIfInteger_string = 0x5ef9;
  static constexpr Tagged_t style_string = 0x5f15;
  static constexpr Tagged_t term_string = 0x5f29;
  static constexpr Tagged_t textInfo_string = 0x5f39;
  static constexpr Tagged_t timeStyle_string = 0x5f4d;
  static constexpr Tagged_t timeZones_string = 0x5f65;
  static constexpr Tagged_t timeZoneName_string = 0x5f7d;
  static constexpr Tagged_t trailingZeroDisplay_string = 0x5f95;
  static constexpr Tagged_t trunc_string = 0x5fb5;
  static constexpr Tagged_t two_digit_string = 0x5fc9;
  static constexpr Tagged_t type_string = 0x5fdd;
  static constexpr Tagged_t unknown_string = 0x5fed;
  static constexpr Tagged_t upper_string = 0x6001;
  static constexpr Tagged_t usage_string = 0x6015;
  static constexpr Tagged_t useGrouping_string = 0x6029;
  static constexpr Tagged_t unitDisplay_string = 0x6041;
  static constexpr Tagged_t weekday_string = 0x6059;
  static constexpr Tagged_t weekend_string = 0x606d;
  static constexpr Tagged_t weeksDisplay_string = 0x6081;
  static constexpr Tagged_t weekInfo_string = 0x6099;
  static constexpr Tagged_t yearName_string = 0x60ad;
  static constexpr Tagged_t yearsDisplay_string = 0x60c1;
  static constexpr Tagged_t add_string = 0x60d9;
  static constexpr Tagged_t AggregateError_string = 0x60e9;
  static constexpr Tagged_t always_string = 0x6105;
  static constexpr Tagged_t anonymous_function_string = 0x6119;
  static constexpr Tagged_t anonymous_string = 0x6139;
  static constexpr Tagged_t apply_string = 0x6151;
  static constexpr Tagged_t Arguments_string = 0x6165;
  static constexpr Tagged_t arguments_string = 0x617d;
  static constexpr Tagged_t arguments_to_string = 0x6195;
  static constexpr Tagged_t Array_string = 0x61b5;
  static constexpr Tagged_t array_to_string = 0x61c9;
  static constexpr Tagged_t ArrayBuffer_string = 0x61e5;
  static constexpr Tagged_t ArrayIterator_string = 0x61fd;
  static constexpr Tagged_t as_string = 0x6219;
  static constexpr Tagged_t assert_string = 0x6229;
  static constexpr Tagged_t async_string = 0x623d;
  static constexpr Tagged_t AtomicsCondition_string = 0x6251;
  static constexpr Tagged_t AtomicsMutex_string = 0x6271;
  static constexpr Tagged_t auto_string = 0x628d;
  static constexpr Tagged_t await_string = 0x629d;
  static constexpr Tagged_t BigInt_string = 0x62b1;
  static constexpr Tagged_t bigint_string = 0x62c5;
  static constexpr Tagged_t BigInt64Array_string = 0x62d9;
  static constexpr Tagged_t BigUint64Array_string = 0x62f5;
  static constexpr Tagged_t bind_string = 0x6311;
  static constexpr Tagged_t blank_string = 0x6321;
  static constexpr Tagged_t Boolean_string = 0x6335;
  static constexpr Tagged_t boolean_string = 0x6349;
  static constexpr Tagged_t boolean_to_string = 0x635d;
  static constexpr Tagged_t bound__string = 0x6379;
  static constexpr Tagged_t buffer_string = 0x638d;
  static constexpr Tagged_t byte_length_string = 0x63a1;
  static constexpr Tagged_t byte_offset_string = 0x63b9;
  static constexpr Tagged_t CompileError_string = 0x63d1;
  static constexpr Tagged_t calendar_string = 0x63e9;
  static constexpr Tagged_t callee_string = 0x63fd;
  static constexpr Tagged_t caller_string = 0x6411;
  static constexpr Tagged_t cause_string = 0x6425;
  static constexpr Tagged_t character_string = 0x6439;
  static constexpr Tagged_t closure_string = 0x6451;
  static constexpr Tagged_t code_string = 0x6469;
  static constexpr Tagged_t column_string = 0x6479;
  static constexpr Tagged_t computed_string = 0x648d;
  static constexpr Tagged_t configurable_string = 0x64a5;
  static constexpr Tagged_t conjunction_string = 0x64bd;
  static constexpr Tagged_t console_string = 0x64d5;
  static constexpr Tagged_t constrain_string = 0x64e9;
  static constexpr Tagged_t construct_string = 0x6501;
  static constexpr Tagged_t current_string = 0x6519;
  static constexpr Tagged_t Date_string = 0x652d;
  static constexpr Tagged_t date_to_string = 0x653d;
  static constexpr Tagged_t dateAdd_string = 0x6559;
  static constexpr Tagged_t dateFromFields_string = 0x656d;
  static constexpr Tagged_t dateUntil_string = 0x6589;
  static constexpr Tagged_t day_string = 0x65a1;
  static constexpr Tagged_t dayOfWeek_string = 0x65b1;
  static constexpr Tagged_t dayOfYear_string = 0x65c9;
  static constexpr Tagged_t days_string = 0x65e1;
  static constexpr Tagged_t daysInMonth_string = 0x65f1;
  static constexpr Tagged_t daysInWeek_string = 0x6609;
  static constexpr Tagged_t daysInYear_string = 0x6621;
  static constexpr Tagged_t default_string = 0x6639;
  static constexpr Tagged_t defineProperty_string = 0x664d;
  static constexpr Tagged_t deleteProperty_string = 0x6669;
  static constexpr Tagged_t disjunction_string = 0x6685;
  static constexpr Tagged_t done_string = 0x669d;
  static constexpr Tagged_t dot_brand_string = 0x66ad;
  static constexpr Tagged_t dot_catch_string = 0x66c1;
  static constexpr Tagged_t dot_default_string = 0x66d5;
  static constexpr Tagged_t dot_for_string = 0x66e9;
  static constexpr Tagged_t dot_generator_object_string = 0x66f9;
  static constexpr Tagged_t dot_home_object_string = 0x6719;
  static constexpr Tagged_t dot_new_target_string = 0x6731;
  static constexpr Tagged_t dot_result_string = 0x6749;
  static constexpr Tagged_t dot_repl_result_string = 0x675d;
  static constexpr Tagged_t dot_static_home_object_string = 0x6775;
  static constexpr Tagged_t dot_string = 0x471d;
  static constexpr Tagged_t dot_switch_tag_string = 0x6795;
  static constexpr Tagged_t dotAll_string = 0x67ad;
  static constexpr Tagged_t Error_string = 0x67c1;
  static constexpr Tagged_t EvalError_string = 0x67d5;
  static constexpr Tagged_t enumerable_string = 0x67ed;
  static constexpr Tagged_t element_string = 0x6805;
  static constexpr Tagged_t epochMicroseconds_string = 0x6819;
  static constexpr Tagged_t epochMilliseconds_string = 0x6839;
  static constexpr Tagged_t epochNanoseconds_string = 0x6859;
  static constexpr Tagged_t epochSeconds_string = 0x6875;
  static constexpr Tagged_t era_string = 0x688d;
  static constexpr Tagged_t eraYear_string = 0x689d;
  static constexpr Tagged_t errors_string = 0x68b1;
  static constexpr Tagged_t error_to_string = 0x68c5;
  static constexpr Tagged_t eval_string = 0x68e1;
  static constexpr Tagged_t exception_string = 0x68f1;
  static constexpr Tagged_t exec_string = 0x6909;
  static constexpr Tagged_t false_string = 0x6919;
  static constexpr Tagged_t fields_string = 0x692d;
  static constexpr Tagged_t FinalizationRegistry_string = 0x6941;
  static constexpr Tagged_t flags_string = 0x6961;
  static constexpr Tagged_t Float32Array_string = 0x6975;
  static constexpr Tagged_t Float64Array_string = 0x698d;
  static constexpr Tagged_t fractionalSecondDigits_string = 0x69a5;
  static constexpr Tagged_t from_string = 0x69c9;
  static constexpr Tagged_t Function_string = 0x69d9;
  static constexpr Tagged_t function_native_code_string = 0x69ed;
  static constexpr Tagged_t function_string = 0x6a19;
  static constexpr Tagged_t function_to_string = 0x6a2d;
  static constexpr Tagged_t Generator_string = 0x6a4d;
  static constexpr Tagged_t get_space_string = 0x6a65;
  static constexpr Tagged_t get_string = 0x6a75;
  static constexpr Tagged_t getOffsetNanosecondsFor_string = 0x6a85;
  static constexpr Tagged_t getOwnPropertyDescriptor_string = 0x6aa9;
  static constexpr Tagged_t getPossibleInstantsFor_string = 0x6acd;
  static constexpr Tagged_t getPrototypeOf_string = 0x6af1;
  static constexpr Tagged_t global_string = 0x6b0d;
  static constexpr Tagged_t globalThis_string = 0x6b21;
  static constexpr Tagged_t groups_string = 0x6b39;
  static constexpr Tagged_t growable_string = 0x6b4d;
  static constexpr Tagged_t has_string = 0x6b61;
  static constexpr Tagged_t hasIndices_string = 0x6b71;
  static constexpr Tagged_t hour_string = 0x6b89;
  static constexpr Tagged_t hours_string = 0x6b99;
  static constexpr Tagged_t hoursInDay_string = 0x6bad;
  static constexpr Tagged_t ignoreCase_string = 0x6bc5;
  static constexpr Tagged_t id_string = 0x6bdd;
  static constexpr Tagged_t illegal_access_string = 0x6bed;
  static constexpr Tagged_t illegal_argument_string = 0x6c09;
  static constexpr Tagged_t inLeapYear_string = 0x6c25;
  static constexpr Tagged_t index_string = 0x6c3d;
  static constexpr Tagged_t indices_string = 0x6c51;
  static constexpr Tagged_t Infinity_string = 0x6c65;
  static constexpr Tagged_t infinity_string = 0x6c79;
  static constexpr Tagged_t input_string = 0x6c8d;
  static constexpr Tagged_t Int16Array_string = 0x6ca1;
  static constexpr Tagged_t Int32Array_string = 0x6cb9;
  static constexpr Tagged_t Int8Array_string = 0x6cd1;
  static constexpr Tagged_t isExtensible_string = 0x6ce9;
  static constexpr Tagged_t iso8601_string = 0x6d01;
  static constexpr Tagged_t isoDay_string = 0x6d15;
  static constexpr Tagged_t isoHour_string = 0x6d29;
  static constexpr Tagged_t isoMicrosecond_string = 0x6d3d;
  static constexpr Tagged_t isoMillisecond_string = 0x6d59;
  static constexpr Tagged_t isoMinute_string = 0x6d75;
  static constexpr Tagged_t isoMonth_string = 0x6d8d;
  static constexpr Tagged_t isoNanosecond_string = 0x6da1;
  static constexpr Tagged_t isoSecond_string = 0x6dbd;
  static constexpr Tagged_t isoYear_string = 0x6dd5;
  static constexpr Tagged_t jsMemoryEstimate_string = 0x6de9;
  static constexpr Tagged_t jsMemoryRange_string = 0x6e05;
  static constexpr Tagged_t keys_string = 0x6e21;
  static constexpr Tagged_t largestUnit_string = 0x6e31;
  static constexpr Tagged_t lastIndex_string = 0x6e49;
  static constexpr Tagged_t length_string = 0x6e61;
  static constexpr Tagged_t let_string = 0x6e75;
  static constexpr Tagged_t line_string = 0x6e85;
  static constexpr Tagged_t linear_string = 0x6e95;
  static constexpr Tagged_t LinkError_string = 0x6ea9;
  static constexpr Tagged_t long_string = 0x6ec1;
  static constexpr Tagged_t Map_string = 0x6ed1;
  static constexpr Tagged_t MapIterator_string = 0x6ee1;
  static constexpr Tagged_t max_byte_length_string = 0x6ef9;
  static constexpr Tagged_t medium_string = 0x6f15;
  static constexpr Tagged_t mergeFields_string = 0x6f29;
  static constexpr Tagged_t message_string = 0x6f41;
  static constexpr Tagged_t meta_string = 0x6f55;
  static constexpr Tagged_t minus_Infinity_string = 0x6f65;
  static constexpr Tagged_t microsecond_string = 0x6f7d;
  static constexpr Tagged_t microseconds_string = 0x6f95;
  static constexpr Tagged_t millisecond_string = 0x6fad;
  static constexpr Tagged_t milliseconds_string = 0x6fc5;
  static constexpr Tagged_t minute_string = 0x6fdd;
  static constexpr Tagged_t minutes_string = 0x6ff1;
  static constexpr Tagged_t Module_string = 0x7005;
  static constexpr Tagged_t month_string = 0x7019;
  static constexpr Tagged_t monthDayFromFields_string = 0x702d;
  static constexpr Tagged_t months_string = 0x704d;
  static constexpr Tagged_t monthsInYear_string = 0x7061;
  static constexpr Tagged_t monthCode_string = 0x7079;
  static constexpr Tagged_t multiline_string = 0x7091;
  static constexpr Tagged_t name_string = 0x70a9;
  static constexpr Tagged_t NaN_string = 0x70b9;
  static constexpr Tagged_t nanosecond_string = 0x70c9;
  static constexpr Tagged_t nanoseconds_string = 0x70e1;
  static constexpr Tagged_t narrow_string = 0x70f9;
  static constexpr Tagged_t native_string = 0x710d;
  static constexpr Tagged_t new_target_string = 0x6731;
  static constexpr Tagged_t NFC_string = 0x7121;
  static constexpr Tagged_t NFD_string = 0x7131;
  static constexpr Tagged_t NFKC_string = 0x7141;
  static constexpr Tagged_t NFKD_string = 0x7151;
  static constexpr Tagged_t not_equal_string = 0x7161;
  static constexpr Tagged_t null_string = 0x7179;
  static constexpr Tagged_t null_to_string = 0x7189;
  static constexpr Tagged_t Number_string = 0x71a5;
  static constexpr Tagged_t number_string = 0x71b9;
  static constexpr Tagged_t number_to_string = 0x71cd;
  static constexpr Tagged_t Object_string = 0x71e9;
  static constexpr Tagged_t object_string = 0x71fd;
  static constexpr Tagged_t object_to_string = 0x7211;
  static constexpr Tagged_t of_string = 0x722d;
  static constexpr Tagged_t offset_string = 0x723d;
  static constexpr Tagged_t offsetNanoseconds_string = 0x7251;
  static constexpr Tagged_t ok_string = 0x7271;
  static constexpr Tagged_t one_string = 0x474d;
  static constexpr Tagged_t other_string = 0x7281;
  static constexpr Tagged_t overflow_string = 0x7295;
  static constexpr Tagged_t ownKeys_string = 0x72a9;
  static constexpr Tagged_t percent_string = 0x72bd;
  static constexpr Tagged_t plainDate_string = 0x72d1;
  static constexpr Tagged_t plainTime_string = 0x72e9;
  static constexpr Tagged_t position_string = 0x7301;
  static constexpr Tagged_t preventExtensions_string = 0x7315;
  static constexpr Tagged_t private_constructor_string = 0x7335;
  static constexpr Tagged_t Promise_string = 0x734d;
  static constexpr Tagged_t proto_string = 0x7361;
  static constexpr Tagged_t prototype_string = 0x7379;
  static constexpr Tagged_t proxy_string = 0x7391;
  static constexpr Tagged_t Proxy_string = 0x73a5;
  static constexpr Tagged_t query_colon_string = 0x73b9;
  static constexpr Tagged_t RangeError_string = 0x73c9;
  static constexpr Tagged_t raw_json_string = 0x73e1;
  static constexpr Tagged_t raw_string = 0x73f5;
  static constexpr Tagged_t ReferenceError_string = 0x7405;
  static constexpr Tagged_t ReflectGet_string = 0x7421;
  static constexpr Tagged_t ReflectHas_string = 0x7439;
  static constexpr Tagged_t RegExp_string = 0x7451;
  static constexpr Tagged_t regexp_to_string = 0x7465;
  static constexpr Tagged_t reject_string = 0x7481;
  static constexpr Tagged_t relativeTo_string = 0x7495;
  static constexpr Tagged_t resizable_string = 0x74ad;
  static constexpr Tagged_t ResizableArrayBuffer_string = 0x74c5;
  static constexpr Tagged_t return_string = 0x74e5;
  static constexpr Tagged_t revoke_string = 0x74f9;
  static constexpr Tagged_t roundingIncrement_string = 0x750d;
  static constexpr Tagged_t RuntimeError_string = 0x752d;
  static constexpr Tagged_t WebAssemblyException_string = 0x7545;
  static constexpr Tagged_t Script_string = 0x7569;
  static constexpr Tagged_t script_string = 0x757d;
  static constexpr Tagged_t second_string = 0x7591;
  static constexpr Tagged_t seconds_string = 0x75a5;
  static constexpr Tagged_t short_string = 0x75b9;
  static constexpr Tagged_t Set_string = 0x75cd;
  static constexpr Tagged_t sentence_string = 0x75dd;
  static constexpr Tagged_t set_space_string = 0x75f1;
  static constexpr Tagged_t set_string = 0x7601;
  static constexpr Tagged_t SetIterator_string = 0x7611;
  static constexpr Tagged_t setPrototypeOf_string = 0x7629;
  static constexpr Tagged_t ShadowRealm_string = 0x7645;
  static constexpr Tagged_t SharedArray_string = 0x765d;
  static constexpr Tagged_t SharedArrayBuffer_string = 0x7675;
  static constexpr Tagged_t SharedStruct_string = 0x7695;
  static constexpr Tagged_t sign_string = 0x76ad;
  static constexpr Tagged_t smallestUnit_string = 0x76bd;
  static constexpr Tagged_t source_string = 0x76d5;
  static constexpr Tagged_t sourceText_string = 0x76e9;
  static constexpr Tagged_t stack_string = 0x7701;
  static constexpr Tagged_t stackTraceLimit_string = 0x7715;
  static constexpr Tagged_t sticky_string = 0x7731;
  static constexpr Tagged_t String_string = 0x7745;
  static constexpr Tagged_t string_string = 0x7759;
  static constexpr Tagged_t string_to_string = 0x776d;
  static constexpr Tagged_t Symbol_iterator_string = 0x7789;
  static constexpr Tagged_t symbol_species_string = 0x77a5;
  static constexpr Tagged_t Symbol_species_string = 0x77c1;
  static constexpr Tagged_t Symbol_string = 0x77dd;
  static constexpr Tagged_t symbol_string = 0x77f1;
  static constexpr Tagged_t SyntaxError_string = 0x7805;
  static constexpr Tagged_t target_string = 0x781d;
  static constexpr Tagged_t this_function_string = 0x7831;
  static constexpr Tagged_t this_string = 0x784d;
  static constexpr Tagged_t throw_string = 0x785d;
  static constexpr Tagged_t timed_out_string = 0x7871;
  static constexpr Tagged_t timeZone_string = 0x7889;
  static constexpr Tagged_t toJSON_string = 0x789d;
  static constexpr Tagged_t toString_string = 0x78b1;
  static constexpr Tagged_t true_string = 0x78c5;
  static constexpr Tagged_t total_string = 0x78d5;
  static constexpr Tagged_t TypeError_string = 0x78e9;
  static constexpr Tagged_t Uint16Array_string = 0x7901;
  static constexpr Tagged_t Uint32Array_string = 0x7919;
  static constexpr Tagged_t Uint8Array_string = 0x7931;
  static constexpr Tagged_t Uint8ClampedArray_string = 0x7949;
  static constexpr Tagged_t undefined_string = 0x7969;
  static constexpr Tagged_t undefined_to_string = 0x7981;
  static constexpr Tagged_t unicode_string = 0x79a1;
  static constexpr Tagged_t unicodeSets_string = 0x79b5;
  static constexpr Tagged_t unit_string = 0x79cd;
  static constexpr Tagged_t URIError_string = 0x79dd;
  static constexpr Tagged_t UTC_string = 0x79f1;
  static constexpr Tagged_t value_string = 0x7a01;
  static constexpr Tagged_t valueOf_string = 0x7a15;
  static constexpr Tagged_t WeakMap_string = 0x7a29;
  static constexpr Tagged_t WeakRef_string = 0x7a3d;
  static constexpr Tagged_t WeakSet_string = 0x7a51;
  static constexpr Tagged_t week_string = 0x7a65;
  static constexpr Tagged_t weeks_string = 0x7a75;
  static constexpr Tagged_t weekOfYear_string = 0x7a89;
  static constexpr Tagged_t word_string = 0x7aa1;
  static constexpr Tagged_t writable_string = 0x7ab1;
  static constexpr Tagged_t yearMonthFromFields_string = 0x7ac5;
  static constexpr Tagged_t year_string = 0x7ae5;
  static constexpr Tagged_t years_string = 0x7af5;
  static constexpr Tagged_t zero_string = 0x473d;
  static constexpr Tagged_t array_buffer_wasm_memory_symbol = 0x7cd9;
  static constexpr Tagged_t call_site_info_symbol = 0x7ce9;
  static constexpr Tagged_t console_context_id_symbol = 0x7cf9;
  static constexpr Tagged_t console_context_name_symbol = 0x7d09;
  static constexpr Tagged_t class_fields_symbol = 0x7d19;
  static constexpr Tagged_t class_positions_symbol = 0x7d29;
  static constexpr Tagged_t elements_transition_symbol = 0x7d39;
  static constexpr Tagged_t error_end_pos_symbol = 0x7d49;
  static constexpr Tagged_t error_script_symbol = 0x7d59;
  static constexpr Tagged_t error_stack_symbol = 0x7d69;
  static constexpr Tagged_t error_start_pos_symbol = 0x7d79;
  static constexpr Tagged_t frozen_symbol = 0x7d89;
  static constexpr Tagged_t interpreter_trampoline_symbol = 0x7d99;
  static constexpr Tagged_t mega_dom_symbol = 0x7da9;
  static constexpr Tagged_t megamorphic_symbol = 0x7db9;
  static constexpr Tagged_t native_context_index_symbol = 0x7dc9;
  static constexpr Tagged_t nonextensible_symbol = 0x7dd9;
  static constexpr Tagged_t not_mapped_symbol = 0x7de9;
  static constexpr Tagged_t promise_debug_marker_symbol = 0x7df9;
  static constexpr Tagged_t promise_debug_message_symbol = 0x7e09;
  static constexpr Tagged_t promise_forwarding_handler_symbol = 0x7e19;
  static constexpr Tagged_t promise_handled_by_symbol = 0x7e29;
  static constexpr Tagged_t promise_awaited_by_symbol = 0x7e39;
  static constexpr Tagged_t regexp_result_names_symbol = 0x7e49;
  static constexpr Tagged_t regexp_result_regexp_input_symbol = 0x7e59;
  static constexpr Tagged_t regexp_result_regexp_last_index_symbol = 0x7e69;
  static constexpr Tagged_t sealed_symbol = 0x7e79;
  static constexpr Tagged_t strict_function_transition_symbol = 0x7e89;
  static constexpr Tagged_t template_literal_function_literal_id_symbol =
      0x7e99;
  static constexpr Tagged_t template_literal_slot_id_symbol = 0x7ea9;
  static constexpr Tagged_t wasm_exception_tag_symbol = 0x7eb9;
  static constexpr Tagged_t wasm_exception_values_symbol = 0x7ec9;
  static constexpr Tagged_t wasm_uncatchable_symbol = 0x7ed9;
  static constexpr Tagged_t wasm_wrapped_object_symbol = 0x7ee9;
  static constexpr Tagged_t wasm_debug_proxy_cache_symbol = 0x7ef9;
  static constexpr Tagged_t wasm_debug_proxy_names_symbol = 0x7f09;
  static constexpr Tagged_t uninitialized_symbol = 0x7f19;
  static constexpr Tagged_t async_iterator_symbol = 0x7f29;
  static constexpr Tagged_t intl_fallback_symbol = 0x7f59;
  static constexpr Tagged_t match_all_symbol = 0x7f91;
  static constexpr Tagged_t match_symbol = 0x7fbd;
  static constexpr Tagged_t replace_symbol = 0x7fe5;
  static constexpr Tagged_t search_symbol = 0x8011;
  static constexpr Tagged_t split_symbol = 0x803d;
  static constexpr Tagged_t to_primitive_symbol = 0x8065;
  static constexpr Tagged_t unscopables_symbol = 0x8095;
  static constexpr Tagged_t has_instance_symbol = 0x80c5;
  static constexpr Tagged_t to_string_tag_symbol = 0x80f5;
  static constexpr Tagged_t promise_fulfill_reaction_job_task_map = 0x2319;
  static constexpr Tagged_t promise_reject_reaction_job_task_map = 0x2341;
  static constexpr Tagged_t callable_task_map = 0x2369;
  static constexpr Tagged_t callback_task_map = 0x2391;
  static constexpr Tagged_t promise_resolve_thenable_job_task_map = 0x23b9;
  static constexpr Tagged_t function_template_info_map = 0x23e1;
  static constexpr Tagged_t object_template_info_map = 0x2409;
  static constexpr Tagged_t access_check_info_map = 0x2431;
  static constexpr Tagged_t accessor_pair_map = 0x2459;
  static constexpr Tagged_t aliased_arguments_entry_map = 0x2481;
  static constexpr Tagged_t allocation_memento_map = 0x24a9;
  static constexpr Tagged_t array_boilerplate_description_map = 0x24d1;
  static constexpr Tagged_t asm_wasm_data_map = 0x24f9;
  static constexpr Tagged_t async_generator_request_map = 0x2521;
  static constexpr Tagged_t break_point_map = 0x2549;
  static constexpr Tagged_t break_point_info_map = 0x2571;
  static constexpr Tagged_t call_site_info_map = 0x2599;
  static constexpr Tagged_t class_positions_map = 0x25c1;
  static constexpr Tagged_t debug_info_map = 0x25e9;
  static constexpr Tagged_t enum_cache_map = 0x2611;
  static constexpr Tagged_t error_stack_data_map = 0x2639;
  static constexpr Tagged_t function_template_rare_data_map = 0x2661;
  static constexpr Tagged_t interceptor_info_map = 0x2689;
  static constexpr Tagged_t interpreter_data_map = 0x26b1;
  static constexpr Tagged_t module_request_map = 0x26d9;
  static constexpr Tagged_t promise_capability_map = 0x2701;
  static constexpr Tagged_t promise_on_stack_map = 0x2729;
  static constexpr Tagged_t promise_reaction_map = 0x2751;
  static constexpr Tagged_t property_descriptor_object_map = 0x2779;
  static constexpr Tagged_t prototype_info_map = 0x27a1;
  static constexpr Tagged_t regexp_boilerplate_description_map = 0x27c9;
  static constexpr Tagged_t script_map = 0x27f1;
  static constexpr Tagged_t script_or_module_map = 0x2819;
  static constexpr Tagged_t module_info_entry_map = 0x2841;
  static constexpr Tagged_t stack_frame_info_map = 0x2869;
  static constexpr Tagged_t template_object_description_map = 0x2891;
  static constexpr Tagged_t tuple2_map = 0x28b9;
  static constexpr Tagged_t wasm_exception_tag_map = 0x28e1;
  static constexpr Tagged_t wasm_indirect_function_table_map = 0x2909;
  static constexpr Tagged_t sloppy_arguments_elements_map = 0x370d;
  static constexpr Tagged_t descriptor_array_map = 0x2209;
  static constexpr Tagged_t strong_descriptor_array_map = 0x3735;
  static constexpr Tagged_t uncompiled_data_without_preparse_data_map = 0x32fd;
  static constexpr Tagged_t uncompiled_data_with_preparse_data_map = 0x3325;
  static constexpr Tagged_t uncompiled_data_without_preparse_data_with_job_map =
      0x334d;
  static constexpr Tagged_t uncompiled_data_with_preparse_data_and_job_map =
      0x3375;
  static constexpr Tagged_t on_heap_basic_block_profiler_data_map = 0x339d;
  static constexpr Tagged_t turbofan_bitset_type_map = 0x33c5;
  static constexpr Tagged_t turbofan_union_type_map = 0x33ed;
  static constexpr Tagged_t turbofan_range_type_map = 0x3415;
  static constexpr Tagged_t turbofan_heap_constant_type_map = 0x343d;
  static constexpr Tagged_t turbofan_other_number_constant_type_map = 0x3465;
  static constexpr Tagged_t turboshaft_word32type_map = 0x348d;
  static constexpr Tagged_t turboshaft_word32range_type_map = 0x34b5;
  static constexpr Tagged_t turboshaft_word32set_type_map = 0x375d;
  static constexpr Tagged_t turboshaft_word64type_map = 0x34dd;
  static constexpr Tagged_t turboshaft_word64range_type_map = 0x3505;
  static constexpr Tagged_t turboshaft_word64set_type_map = 0x3785;
  static constexpr Tagged_t turboshaft_float64type_map = 0x352d;
  static constexpr Tagged_t turboshaft_float64range_type_map = 0x3555;
  static constexpr Tagged_t turboshaft_float64set_type_map = 0x37ad;
  static constexpr Tagged_t internal_class_map = 0x357d;
  static constexpr Tagged_t smi_pair_map = 0x35a5;
  static constexpr Tagged_t smi_box_map = 0x35cd;
  static constexpr Tagged_t exported_sub_class_base_map = 0x35f5;
  static constexpr Tagged_t exported_sub_class_map = 0x361d;
  static constexpr Tagged_t abstract_internal_class_subclass1_map = 0x3645;
  static constexpr Tagged_t abstract_internal_class_subclass2_map = 0x366d;
  static constexpr Tagged_t internal_class_with_smi_elements_map = 0x37d5;
  static constexpr Tagged_t internal_class_with_struct_elements_map = 0x37fd;
  static constexpr Tagged_t exported_sub_class2_map = 0x3695;
  static constexpr Tagged_t sort_state_map = 0x36bd;
  static constexpr Tagged_t wasm_string_view_iter_map = 0x36e5;
  static constexpr Tagged_t allocation_site_map = 0x2931;
  static constexpr Tagged_t allocation_site_without_weaknext_map = 0x2959;
  static constexpr Tagged_t constructor_string = 0x814d;
  static constexpr Tagged_t next_string = 0x8165;
  static constexpr Tagged_t resolve_string = 0x8175;
  static constexpr Tagged_t then_string = 0x8189;
  static constexpr Tagged_t iterator_symbol = 0x8199;
  static constexpr Tagged_t species_symbol = 0x81a9;
  static constexpr Tagged_t is_concat_spreadable_symbol = 0x81b9;
  static constexpr Tagged_t load_handler1_map = 0x2981;
  static constexpr Tagged_t load_handler2_map = 0x29a9;
  static constexpr Tagged_t load_handler3_map = 0x29d1;
  static constexpr Tagged_t store_handler0_map = 0x29f9;
  static constexpr Tagged_t store_handler1_map = 0x2a21;
  static constexpr Tagged_t store_handler2_map = 0x2a49;
  static constexpr Tagged_t store_handler3_map = 0x2a71;

  static constexpr std::array<Tagged_t, 739> ByRootIndex = {
      free_space_map,
      one_pointer_filler_map,
      two_pointer_filler_map,
      uninitialized_value,
      undefined_value,
      the_hole_value,
      null_value,
      true_value,
      false_value,
      empty_string,
      meta_map,
      byte_array_map,
      fixed_array_map,
      fixed_cow_array_map,
      hash_table_map,
      symbol_map,
      one_byte_string_map,
      one_byte_internalized_string_map,
      scope_info_map,
      shared_function_info_map,
      code_map,
      cell_map,
      global_property_cell_map,
      foreign_map,
      heap_number_map,
      transition_array_map,
      thin_one_byte_string_map,
      feedback_vector_map,
      empty_scope_info,
      empty_fixed_array,
      empty_descriptor_array,
      arguments_marker,
      exception,
      termination_exception,
      optimized_out,
      stale_register,
      script_context_table_map,
      closure_feedback_cell_array_map,
      feedback_metadata_map,
      array_list_map,
      bigint_map,
      object_boilerplate_description_map,
      bytecode_array_map,
      code_data_container_map,
      coverage_info_map,
      fixed_double_array_map,
      global_dictionary_map,
      many_closures_cell_map,
      mega_dom_handler_map,
      module_info_map,
      name_dictionary_map,
      no_closures_cell_map,
      number_dictionary_map,
      one_closure_cell_map,
      ordered_hash_map_map,
      ordered_hash_set_map,
      name_to_index_hash_table_map,
      registered_symbol_table_map,
      ordered_name_dictionary_map,
      preparse_data_map,
      property_array_map,
      accessor_info_map,
      side_effect_call_handler_info_map,
      side_effect_free_call_handler_info_map,
      next_call_side_effect_free_call_handler_info_map,
      simple_number_dictionary_map,
      small_ordered_hash_map_map,
      small_ordered_hash_set_map,
      small_ordered_name_dictionary_map,
      source_text_module_map,
      swiss_name_dictionary_map,
      synthetic_module_map,
      wasm_api_function_ref_map,
      wasm_capi_function_data_map,
      wasm_exported_function_data_map,
      wasm_internal_function_map,
      wasm_js_function_data_map,
      wasm_resume_data_map,
      wasm_type_info_map,
      wasm_continuation_object_map,
      weak_fixed_array_map,
      weak_array_list_map,
      ephemeron_hash_table_map,
      embedder_data_array_map,
      weak_cell_map,
      string_map,
      cons_one_byte_string_map,
      cons_string_map,
      thin_string_map,
      sliced_string_map,
      sliced_one_byte_string_map,
      external_string_map,
      external_one_byte_string_map,
      uncached_external_string_map,
      internalized_string_map,
      external_internalized_string_map,
      external_one_byte_internalized_string_map,
      uncached_external_internalized_string_map,
      uncached_external_one_byte_internalized_string_map,
      uncached_external_one_byte_string_map,
      shared_one_byte_string_map,
      shared_string_map,
      shared_external_one_byte_string_map,
      shared_external_string_map,
      shared_uncached_external_one_byte_string_map,
      shared_uncached_external_string_map,
      shared_thin_one_byte_string_map,
      shared_thin_string_map,
      undefined_map,
      the_hole_map,
      null_map,
      boolean_map,
      uninitialized_map,
      arguments_marker_map,
      exception_map,
      termination_exception_map,
      optimized_out_map,
      stale_register_map,
      self_reference_marker_map,
      basic_block_counters_marker_map,
      empty_enum_cache,
      empty_property_array,
      empty_byte_array,
      empty_object_boilerplate_description,
      empty_array_boilerplate_description,
      empty_closure_feedback_cell_array,
      empty_slow_element_dictionary,
      empty_ordered_hash_map,
      empty_ordered_hash_set,
      empty_feedback_metadata,
      empty_property_dictionary,
      empty_ordered_property_dictionary,
      empty_swiss_property_dictionary,
      noop_interceptor_info,
      empty_array_list,
      empty_weak_fixed_array,
      empty_weak_array_list,
      invalid_prototype_validity_cell,
      nan_value,
      hole_nan_value,
      infinity_value,
      minus_zero_value,
      minus_infinity_value,
      max_safe_integer,
      max_uint_32,
      smi_min_value,
      smi_max_value_plus_one,
      single_character_string_table,
      self_reference_marker,
      basic_block_counters_marker,
      off_heap_trampoline_relocation_info,
      trampoline_trivial_code_data_container,
      trampoline_promise_rejection_code_data_container,
      global_this_binding_scope_info,
      empty_function_scope_info,
      native_scope_info,
      shadow_realm_scope_info,
      empty_symbol_table,
      hash_seed,
      adoptText_string,
      approximatelySign_string,
      baseName_string,
      accounting_string,
      breakType_string,
      calendars_string,
      cardinal_string,
      caseFirst_string,
      ceil_string,
      compare_string,
      collation_string,
      collations_string,
      compact_string,
      compactDisplay_string,
      currency_string,
      currencyDisplay_string,
      currencySign_string,
      dateStyle_string,
      dateTimeField_string,
      dayPeriod_string,
      daysDisplay_string,
      decimal_string,
      dialect_string,
      digital_string,
      direction_string,
      endRange_string,
      engineering_string,
      exceptZero_string,
      expand_string,
      exponentInteger_string,
      exponentMinusSign_string,
      exponentSeparator_string,
      fallback_string,
      first_string,
      firstDay_string,
      floor_string,
      format_string,
      fraction_string,
      fractionalDigits_string,
      fractionalSecond_string,
      full_string,
      granularity_string,
      grapheme_string,
      group_string,
      h11_string,
      h12_string,
      h23_string,
      h24_string,
      halfCeil_string,
      halfEven_string,
      halfExpand_string,
      halfFloor_string,
      halfTrunc_string,
      hour12_string,
      hourCycle_string,
      hourCycles_string,
      hoursDisplay_string,
      ideo_string,
      ignorePunctuation_string,
      Invalid_Date_string,
      integer_string,
      isWordLike_string,
      kana_string,
      language_string,
      languageDisplay_string,
      lessPrecision_string,
      letter_string,
      list_string,
      literal_string,
      locale_string,
      loose_string,
      lower_string,
      ltr_string,
      maximumFractionDigits_string,
      maximumSignificantDigits_string,
      microsecondsDisplay_string,
      millisecondsDisplay_string,
      min2_string,
      minimalDays_string,
      minimumFractionDigits_string,
      minimumIntegerDigits_string,
      minimumSignificantDigits_string,
      minus_0,
      minusSign_string,
      minutesDisplay_string,
      monthsDisplay_string,
      morePrecision_string,
      nan_string,
      nanosecondsDisplay_string,
      narrowSymbol_string,
      negative_string,
      never_string,
      none_string,
      notation_string,
      normal_string,
      numberingSystem_string,
      numberingSystems_string,
      numeric_string,
      ordinal_string,
      percentSign_string,
      plusSign_string,
      quarter_string,
      region_string,
      relatedYear_string,
      roundingMode_string,
      roundingPriority_string,
      rtl_string,
      scientific_string,
      secondsDisplay_string,
      segment_string,
      SegmentIterator_string,
      Segments_string,
      sensitivity_string,
      sep_string,
      shared_string,
      signDisplay_string,
      standard_string,
      startRange_string,
      strict_string,
      stripIfInteger_string,
      style_string,
      term_string,
      textInfo_string,
      timeStyle_string,
      timeZones_string,
      timeZoneName_string,
      trailingZeroDisplay_string,
      trunc_string,
      two_digit_string,
      type_string,
      unknown_string,
      upper_string,
      usage_string,
      useGrouping_string,
      unitDisplay_string,
      weekday_string,
      weekend_string,
      weeksDisplay_string,
      weekInfo_string,
      yearName_string,
      yearsDisplay_string,
      add_string,
      AggregateError_string,
      always_string,
      anonymous_function_string,
      anonymous_string,
      apply_string,
      Arguments_string,
      arguments_string,
      arguments_to_string,
      Array_string,
      array_to_string,
      ArrayBuffer_string,
      ArrayIterator_string,
      as_string,
      assert_string,
      async_string,
      AtomicsCondition_string,
      AtomicsMutex_string,
      auto_string,
      await_string,
      BigInt_string,
      bigint_string,
      BigInt64Array_string,
      BigUint64Array_string,
      bind_string,
      blank_string,
      Boolean_string,
      boolean_string,
      boolean_to_string,
      bound__string,
      buffer_string,
      byte_length_string,
      byte_offset_string,
      CompileError_string,
      calendar_string,
      callee_string,
      caller_string,
      cause_string,
      character_string,
      closure_string,
      code_string,
      column_string,
      computed_string,
      configurable_string,
      conjunction_string,
      console_string,
      constrain_string,
      construct_string,
      current_string,
      Date_string,
      date_to_string,
      dateAdd_string,
      dateFromFields_string,
      dateUntil_string,
      day_string,
      dayOfWeek_string,
      dayOfYear_string,
      days_string,
      daysInMonth_string,
      daysInWeek_string,
      daysInYear_string,
      default_string,
      defineProperty_string,
      deleteProperty_string,
      disjunction_string,
      done_string,
      dot_brand_string,
      dot_catch_string,
      dot_default_string,
      dot_for_string,
      dot_generator_object_string,
      dot_home_object_string,
      dot_new_target_string,
      dot_result_string,
      dot_repl_result_string,
      dot_static_home_object_string,
      dot_string,
      dot_switch_tag_string,
      dotAll_string,
      Error_string,
      EvalError_string,
      enumerable_string,
      element_string,
      epochMicroseconds_string,
      epochMilliseconds_string,
      epochNanoseconds_string,
      epochSeconds_string,
      era_string,
      eraYear_string,
      errors_string,
      error_to_string,
      eval_string,
      exception_string,
      exec_string,
      false_string,
      fields_string,
      FinalizationRegistry_string,
      flags_string,
      Float32Array_string,
      Float64Array_string,
      fractionalSecondDigits_string,
      from_string,
      Function_string,
      function_native_code_string,
      function_string,
      function_to_string,
      Generator_string,
      get_space_string,
      get_string,
      getOffsetNanosecondsFor_string,
      getOwnPropertyDescriptor_string,
      getPossibleInstantsFor_string,
      getPrototypeOf_string,
      global_string,
      globalThis_string,
      groups_string,
      growable_string,
      has_string,
      hasIndices_string,
      hour_string,
      hours_string,
      hoursInDay_string,
      ignoreCase_string,
      id_string,
      illegal_access_string,
      illegal_argument_string,
      inLeapYear_string,
      index_string,
      indices_string,
      Infinity_string,
      infinity_string,
      input_string,
      Int16Array_string,
      Int32Array_string,
      Int8Array_string,
      isExtensible_string,
      iso8601_string,
      isoDay_string,
      isoHour_string,
      isoMicrosecond_string,
      isoMillisecond_string,
      isoMinute_string,
      isoMonth_string,
      isoNanosecond_string,
      isoSecond_string,
      isoYear_string,
      jsMemoryEstimate_string,
      jsMemoryRange_string,
      keys_string,
      largestUnit_string,
      lastIndex_string,
      length_string,
      let_string,
      line_string,
      linear_string,
      LinkError_string,
      long_string,
      Map_string,
      MapIterator_string,
      max_byte_length_string,
      medium_string,
      mergeFields_string,
      message_string,
      meta_string,
      minus_Infinity_string,
      microsecond_string,
      microseconds_string,
      millisecond_string,
      milliseconds_string,
      minute_string,
      minutes_string,
      Module_string,
      month_string,
      monthDayFromFields_string,
      months_string,
      monthsInYear_string,
      monthCode_string,
      multiline_string,
      name_string,
      NaN_string,
      nanosecond_string,
      nanoseconds_string,
      narrow_string,
      native_string,
      new_target_string,
      NFC_string,
      NFD_string,
      NFKC_string,
      NFKD_string,
      not_equal_string,
      null_string,
      null_to_string,
      Number_string,
      number_string,
      number_to_string,
      Object_string,
      object_string,
      object_to_string,
      of_string,
      offset_string,
      offsetNanoseconds_string,
      ok_string,
      one_string,
      other_string,
      overflow_string,
      ownKeys_string,
      percent_string,
      plainDate_string,
      plainTime_string,
      position_string,
      preventExtensions_string,
      private_constructor_string,
      Promise_string,
      proto_string,
      prototype_string,
      proxy_string,
      Proxy_string,
      query_colon_string,
      RangeError_string,
      raw_json_string,
      raw_string,
      ReferenceError_string,
      ReflectGet_string,
      ReflectHas_string,
      RegExp_string,
      regexp_to_string,
      reject_string,
      relativeTo_string,
      resizable_string,
      ResizableArrayBuffer_string,
      return_string,
      revoke_string,
      roundingIncrement_string,
      RuntimeError_string,
      WebAssemblyException_string,
      Script_string,
      script_string,
      second_string,
      seconds_string,
      short_string,
      Set_string,
      sentence_string,
      set_space_string,
      set_string,
      SetIterator_string,
      setPrototypeOf_string,
      ShadowRealm_string,
      SharedArray_string,
      SharedArrayBuffer_string,
      SharedStruct_string,
      sign_string,
      smallestUnit_string,
      source_string,
      sourceText_string,
      stack_string,
      stackTraceLimit_string,
      sticky_string,
      String_string,
      string_string,
      string_to_string,
      Symbol_iterator_string,
      symbol_species_string,
      Symbol_species_string,
      Symbol_string,
      symbol_string,
      SyntaxError_string,
      target_string,
      this_function_string,
      this_string,
      throw_string,
      timed_out_string,
      timeZone_string,
      toJSON_string,
      toString_string,
      true_string,
      total_string,
      TypeError_string,
      Uint16Array_string,
      Uint32Array_string,
      Uint8Array_string,
      Uint8ClampedArray_string,
      undefined_string,
      undefined_to_string,
      unicode_string,
      unicodeSets_string,
      unit_string,
      URIError_string,
      UTC_string,
      value_string,
      valueOf_string,
      WeakMap_string,
      WeakRef_string,
      WeakSet_string,
      week_string,
      weeks_string,
      weekOfYear_string,
      word_string,
      writable_string,
      yearMonthFromFields_string,
      year_string,
      years_string,
      zero_string,
      array_buffer_wasm_memory_symbol,
      call_site_info_symbol,
      console_context_id_symbol,
      console_context_name_symbol,
      class_fields_symbol,
      class_positions_symbol,
      elements_transition_symbol,
      error_end_pos_symbol,
      error_script_symbol,
      error_stack_symbol,
      error_start_pos_symbol,
      frozen_symbol,
      interpreter_trampoline_symbol,
      mega_dom_symbol,
      megamorphic_symbol,
      native_context_index_symbol,
      nonextensible_symbol,
      not_mapped_symbol,
      promise_debug_marker_symbol,
      promise_debug_message_symbol,
      promise_forwarding_handler_symbol,
      promise_handled_by_symbol,
      promise_awaited_by_symbol,
      regexp_result_names_symbol,
      regexp_result_regexp_input_symbol,
      regexp_result_regexp_last_index_symbol,
      sealed_symbol,
      strict_function_transition_symbol,
      template_literal_function_literal_id_symbol,
      template_literal_slot_id_symbol,
      wasm_exception_tag_symbol,
      wasm_exception_values_symbol,
      wasm_uncatchable_symbol,
      wasm_wrapped_object_symbol,
      wasm_debug_proxy_cache_symbol,
      wasm_debug_proxy_names_symbol,
      uninitialized_symbol,
      async_iterator_symbol,
      intl_fallback_symbol,
      match_all_symbol,
      match_symbol,
      replace_symbol,
      search_symbol,
      split_symbol,
      to_primitive_symbol,
      unscopables_symbol,
      has_instance_symbol,
      to_string_tag_symbol,
      promise_fulfill_reaction_job_task_map,
      promise_reject_reaction_job_task_map,
      callable_task_map,
      callback_task_map,
      promise_resolve_thenable_job_task_map,
      function_template_info_map,
      object_template_info_map,
      access_check_info_map,
      accessor_pair_map,
      aliased_arguments_entry_map,
      allocation_memento_map,
      array_boilerplate_description_map,
      asm_wasm_data_map,
      async_generator_request_map,
      break_point_map,
      break_point_info_map,
      call_site_info_map,
      class_positions_map,
      debug_info_map,
      enum_cache_map,
      error_stack_data_map,
      function_template_rare_data_map,
      interceptor_info_map,
      interpreter_data_map,
      module_request_map,
      promise_capability_map,
      promise_on_stack_map,
      promise_reaction_map,
      property_descriptor_object_map,
      prototype_info_map,
      regexp_boilerplate_description_map,
      script_map,
      script_or_module_map,
      module_info_entry_map,
      stack_frame_info_map,
      template_object_description_map,
      tuple2_map,
      wasm_exception_tag_map,
      wasm_indirect_function_table_map,
      sloppy_arguments_elements_map,
      descriptor_array_map,
      strong_descriptor_array_map,
      uncompiled_data_without_preparse_data_map,
      uncompiled_data_with_preparse_data_map,
      uncompiled_data_without_preparse_data_with_job_map,
      uncompiled_data_with_preparse_data_and_job_map,
      on_heap_basic_block_profiler_data_map,
      turbofan_bitset_type_map,
      turbofan_union_type_map,
      turbofan_range_type_map,
      turbofan_heap_constant_type_map,
      turbofan_other_number_constant_type_map,
      turboshaft_word32type_map,
      turboshaft_word32range_type_map,
      turboshaft_word32set_type_map,
      turboshaft_word64type_map,
      turboshaft_word64range_type_map,
      turboshaft_word64set_type_map,
      turboshaft_float64type_map,
      turboshaft_float64range_type_map,
      turboshaft_float64set_type_map,
      internal_class_map,
      smi_pair_map,
      smi_box_map,
      exported_sub_class_base_map,
      exported_sub_class_map,
      abstract_internal_class_subclass1_map,
      abstract_internal_class_subclass2_map,
      internal_class_with_smi_elements_map,
      internal_class_with_struct_elements_map,
      exported_sub_class2_map,
      sort_state_map,
      wasm_string_view_iter_map,
      allocation_site_map,
      allocation_site_without_weaknext_map,
      constructor_string,
      next_string,
      resolve_string,
      then_string,
      iterator_symbol,
      species_symbol,
      is_concat_spreadable_symbol,
      load_handler1_map,
      load_handler2_map,
      load_handler3_map,
      store_handler0_map,
      store_handler1_map,
      store_handler2_map,
      store_handler3_map,
  };
};

}  // namespace internal
}  // namespace v8
#endif  // V8_STATIC_ROOTS_BOOL
#endif  // V8_ROOTS_STATIC_ROOTS_H_
