// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SNAPSHOT_SNAPSHOT_SOURCE_SINK_H_
#define V8_SNAPSHOT_SNAPSHOT_SOURCE_SINK_H_

#include "src/base/logging.h"
#include "src/utils.h"
#include "third_party/zlib/zlib.h"

namespace v8 {
namespace internal {


/**
 * Source to read snapshot and builtins files from.
 *
 * Note: Memory ownership remains with callee.
 */
class SnapshotByteSource final {
 public:
  SnapshotByteSource(const char* data, int length)
      : data_(reinterpret_cast<const byte*>(data)),
        length_(length),
        position_(0) {
    // printf("Ignoring: Created source: length=%d\n", length_);
  }

  explicit SnapshotByteSource(Vector<const byte> payload)
      : data_(payload.start()), length_(payload.length()), position_(0) {
    // printf("Created explicit source: length=%d\n", length_);
    Decompress();
  }

  ~SnapshotByteSource() {}

  bool HasMore() { return position_ < length_; }

  byte Get() {
    DCHECK(position_ < length_);
    return data_[position_++];
  }

  void Advance(int by) { position_ += by; }

  void CopyRaw(byte* to, int number_of_bytes) {
    memcpy(to, data_ + position_, number_of_bytes);
    position_ += number_of_bytes;
  }

  inline int GetInt() {
    // This way of decoding variable-length encoded integers does not
    // suffer from branch mispredictions.
    DCHECK(position_ + 3 < length_);
    uint32_t answer = data_[position_];
    answer |= data_[position_ + 1] << 8;
    answer |= data_[position_ + 2] << 16;
    answer |= data_[position_ + 3] << 24;
    int bytes = (answer & 3) + 1;
    Advance(bytes);
    uint32_t mask = 0xffffffffu;
    mask >>= 32 - (bytes << 3);
    answer &= mask;
    answer >>= 2;
    return answer;
  }

  // Returns length.
  int GetBlob(const byte** data);

  int position() { return position_; }

  static const int kChunkSize = 1024 * 1024;

 private:
  const byte* data_;
  List<byte> decompressed_data_;
  int length_;
  int position_;

  void Decompress() {
    int return_value;
    unsigned have;
    z_stream stream;
    byte out[kChunkSize];

    stream.zalloc = Z_NULL;
    stream.zfree = Z_NULL;
    stream.opaque = Z_NULL;
    stream.avail_in = 0;
    stream.next_in = Z_NULL;
    return_value = inflateInit(&stream);
    CHECK_EQ(Z_OK, return_value);

    int bytes_written = 0;

    do {
      stream.avail_in = length_ - bytes_written;
      stream.next_in = const_cast<byte*>(data_) + bytes_written;

      do {
        stream.avail_out = kChunkSize;
        stream.next_out = out;
        return_value = inflate(&stream, Z_NO_FLUSH);
        CHECK_NE(Z_STREAM_ERROR, return_value);
        switch (return_value) {
          case Z_NEED_DICT:
          case Z_DATA_ERROR:
          case Z_MEM_ERROR:
            (void)inflateEnd(&stream);
            UNREACHABLE();
        }
        have = kChunkSize - stream.avail_out;
        // printf("have: %d\n", have);
        decompressed_data_.AddAll(Vector<byte>(out, have));
        bytes_written += have;
      } while (stream.avail_out == 0);
    } while (return_value != Z_STREAM_END);

    data_ = decompressed_data_.begin();
    length_ = have;

    (void)inflateEnd(&stream);
  }

  DISALLOW_COPY_AND_ASSIGN(SnapshotByteSource);
};


/**
 * Sink to write snapshot files to.
 *
 * Subclasses must implement actual storage or i/o.
 */
class SnapshotByteSink {
 public:
  SnapshotByteSink() {}
  explicit SnapshotByteSink(int initial_size) : data_(initial_size) {}

  ~SnapshotByteSink() {}

  void Put(byte b, const char* description) { data_.Add(b); }

  void PutSection(int b, const char* description) {
    DCHECK_LE(b, kMaxUInt8);
    Put(static_cast<byte>(b), description);
  }

  void PutInt(uintptr_t integer, const char* description);
  void PutRaw(const byte* data, int number_of_bytes, const char* description);
  int Position() { return data_.length(); }

  static const int kChunkSize = 1024 * 1024;
  static const int compression_level = 9;

  const List<byte>* data() {
    // printf("ByteSink->data(): length=%d\n", data_.length());

    int return_value, flush_status;
    unsigned have;
    z_stream stream;
    byte out[kChunkSize];

    stream.zalloc = Z_NULL;
    stream.zfree = Z_NULL;
    stream.opaque = Z_NULL;
    return_value = deflateInit(&stream, compression_level);
    CHECK_EQ(Z_OK, return_value);

    stream.avail_in = data_.length();
    stream.next_in = data_.begin();
    flush_status = Z_FINISH;
    do {
      stream.avail_out = kChunkSize;
      stream.next_out = out;
      return_value = deflate(&stream, flush_status);
      CHECK_NE(Z_STREAM_ERROR, return_value);
      have = kChunkSize - stream.avail_out;
      // printf("have: %d\n", have);
      compressed_data_.AddAll(Vector<byte>(out, have));
    } while (stream.avail_out == 0);
    CHECK_EQ(0, stream.avail_in);
    CHECK_EQ(Z_STREAM_END, return_value);

    (void)deflateEnd(&stream);

    return &compressed_data_;
  }

 private:
  List<byte> data_;
  List<byte> compressed_data_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SNAPSHOT_SNAPSHOT_SOURCE_SINK_H_
