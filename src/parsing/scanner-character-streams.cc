// Copyright 2011 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/parsing/scanner-character-streams.h"

#include <memory>

#include "include/v8.h"
#include "src/counters.h"
#include "src/globals.h"
#include "src/handles.h"
#include "src/objects-inl.h"
#include "src/parsing/scanner.h"
#include "src/unicode-inl.h"

namespace v8 {
namespace internal {

namespace {
const unibrow::uchar kUtf8Bom = 0xfeff;
}  // namespace

// ----------------------------------------------------------------------------
// BufferedUtf16CharacterStreams
//
// A buffered character stream based on a random access character
// source (ReadBlock can be called with pos() pointing to any position,
// even positions before the current).
class BufferedUtf16CharacterStream : public Utf16CharacterStream {
 public:
  BufferedUtf16CharacterStream();

 protected:
  static const size_t kBufferSize = 512;

  bool ReadBlock() override;

  // FillBuffer should read up to kBufferSize characters at position and store
  // them into buffer_[0..]. It returns the number of characters stored.
  virtual size_t FillBuffer(size_t position) = 0;

  // Fixed sized buffer that this class reads from.
  // The base class' buffer_start_ should always point to buffer_.
  uc16 buffer_[kBufferSize];
};

BufferedUtf16CharacterStream::BufferedUtf16CharacterStream()
    : Utf16CharacterStream(buffer_, buffer_, buffer_, 0) {}

bool BufferedUtf16CharacterStream::ReadBlock() {
  size_t position = pos();
  buffer_pos_ = position;
  buffer_start_ = buffer_cursor_ = buffer_;
  buffer_end_ = buffer_ + FillBuffer(position);
  DCHECK_EQ(pos(), position);
  DCHECK_LE(buffer_end_, buffer_start_ + kBufferSize);
  return buffer_cursor_ < buffer_end_;
}

// ----------------------------------------------------------------------------
// GenericStringUtf16CharacterStream.
//
// A stream w/ a data source being a (flattened) Handle<String>.

class GenericStringUtf16CharacterStream : public BufferedUtf16CharacterStream {
 public:
  GenericStringUtf16CharacterStream(Handle<String> data, size_t start_position,
                                    size_t end_position);

 protected:
  size_t FillBuffer(size_t position) override;

  Handle<String> string_;
  size_t length_;
};

GenericStringUtf16CharacterStream::GenericStringUtf16CharacterStream(
    Handle<String> data, size_t start_position, size_t end_position)
    : string_(data), length_(end_position) {
  DCHECK_GE(end_position, start_position);
  DCHECK_GE(static_cast<size_t>(string_->length()),
            end_position - start_position);
  buffer_pos_ = start_position;
}

size_t GenericStringUtf16CharacterStream::FillBuffer(size_t from_pos) {
  if (from_pos >= length_) return 0;

  size_t length = i::Min(kBufferSize, length_ - from_pos);
  String::WriteToFlat<uc16>(*string_, buffer_, static_cast<int>(from_pos),
                            static_cast<int>(from_pos + length));
  return length;
}

// ----------------------------------------------------------------------------
// ExternalTwoByteStringUtf16CharacterStream.
//
// A stream whose data source is a Handle<ExternalTwoByteString>. It avoids
// all data copying.

class ExternalTwoByteStringUtf16CharacterStream : public Utf16CharacterStream {
 public:
  ExternalTwoByteStringUtf16CharacterStream(Handle<ExternalTwoByteString> data,
                                            size_t start_position,
                                            size_t end_position);

 private:
  bool ReadBlock() override;

  const uc16* raw_data_;  // Pointer to the actual array of characters.
  size_t start_pos_;
  size_t end_pos_;
};

ExternalTwoByteStringUtf16CharacterStream::
    ExternalTwoByteStringUtf16CharacterStream(
        Handle<ExternalTwoByteString> data, size_t start_position,
        size_t end_position)
    : raw_data_(data->GetTwoByteData(static_cast<int>(start_position))),
      start_pos_(start_position),
      end_pos_(end_position) {
  buffer_start_ = raw_data_;
  buffer_cursor_ = raw_data_;
  buffer_end_ = raw_data_ + (end_pos_ - start_pos_);
  buffer_pos_ = start_pos_;
}

bool ExternalTwoByteStringUtf16CharacterStream::ReadBlock() {
  size_t position = pos();
  bool have_data = start_pos_ <= position && position < end_pos_;
  if (have_data) {
    buffer_pos_ = start_pos_;
    buffer_cursor_ = raw_data_ + (position - start_pos_),
    buffer_end_ = raw_data_ + (end_pos_ - start_pos_);
  } else {
    buffer_pos_ = position;
    buffer_cursor_ = raw_data_;
    buffer_end_ = raw_data_;
  }
  return have_data;
}

// ----------------------------------------------------------------------------
// ExternalOneByteStringUtf16CharacterStream
//
// A stream whose data source is a Handle<ExternalOneByteString>.

class ExternalOneByteStringUtf16CharacterStream
    : public BufferedUtf16CharacterStream {
 public:
  ExternalOneByteStringUtf16CharacterStream(Handle<ExternalOneByteString> data,
                                            size_t start_position,
                                            size_t end_position);

  // For testing:
  ExternalOneByteStringUtf16CharacterStream(const char* data, size_t length);

 protected:
  size_t FillBuffer(size_t position) override;

  const uint8_t* raw_data_;  // Pointer to the actual array of characters.
  size_t length_;
};

ExternalOneByteStringUtf16CharacterStream::
    ExternalOneByteStringUtf16CharacterStream(
        Handle<ExternalOneByteString> data, size_t start_position,
        size_t end_position)
    : raw_data_(data->GetChars()), length_(end_position) {
  DCHECK(end_position >= start_position);
  buffer_pos_ = start_position;
}

ExternalOneByteStringUtf16CharacterStream::
    ExternalOneByteStringUtf16CharacterStream(const char* data, size_t length)
    : raw_data_(reinterpret_cast<const uint8_t*>(data)), length_(length) {}

size_t ExternalOneByteStringUtf16CharacterStream::FillBuffer(size_t from_pos) {
  if (from_pos >= length_) return 0;

  size_t length = Min(kBufferSize, length_ - from_pos);
  i::CopyCharsUnsigned(buffer_, raw_data_ + from_pos, length);
  return length;
}

// ----------------------------------------------------------------------------
// Chunks - helper for One- + TwoByteExternalStreamingStream
namespace {

struct Chunk {
  enum Type { UNKNOWN, ONE_BYTE, TWO_BYTE };
  Chunk()
      : type(UNKNOWN),
        first_char_start_offset(0),
        data(nullptr),
        byte_length(0),
        char_length(0),
        char_pos(0),
        next(nullptr),
        prev(nullptr) {}
  Chunk(Type type, int first_char_start_offset, const uint8_t* data,
        size_t byte_length, size_t char_length, size_t char_pos)
      : type(type),
        first_char_start_offset(first_char_start_offset),
        data(data),
        byte_length(byte_length),
        char_length(char_length),
        char_pos(char_pos),
        next(nullptr),
        prev(nullptr) {}
  ~Chunk() {
    delete[] data;
    delete next.Value();
  }
  size_t first_char_start() const {
    return char_pos + (first_char_start_offset != 0);
  }
  Type type : 8;
  int first_char_start_offset;
  const uint8_t* data;
  const size_t byte_length;
  const size_t char_length;
  const size_t char_pos;
  base::AtomicValue<Chunk*> next;
  Chunk* prev;
};

class ChunkSource {
 public:
  virtual ~ChunkSource() {}
  virtual Chunk* GetNextChunk() = 0;

 protected:
  static Chunk* CreateOneByteChunk(const uint8_t* data, size_t byte_length,
                                   size_t char_pos) {
    return new Chunk(Chunk::ONE_BYTE, 0, data, byte_length, byte_length,
                     char_pos);
  }
  static Chunk* CreateTwoByteChunk(const uint8_t* data, size_t byte_length,
                                   size_t char_pos, bool odd_start) {
    size_t char_length = (odd_start + byte_length) / 2;
    return new Chunk(Chunk::TWO_BYTE, odd_start, data, byte_length, char_length,
                     char_pos);
  }
};

class Chunks {
 public:
  Chunks(std::unique_ptr<ChunkSource> source, RuntimeCallStats* stats)
      : source_(std::move(source)),
        stats_(stats),
        start_(std::make_shared<Chunk>()),
        current_(start_.get()),
        last_(current_) {}
  Chunks(const Chunks& other)
      : source_(nullptr),
        stats_(nullptr),
        start_(other.start_),
        current_(start_.get()),
        last_(current_) {}

  void GetMoreDataIfNeeded(size_t position) {
    DCHECK_NOT_NULL(source_);
    DCHECK_NOT_NULL(last_);
    size_t char_end_pos = last_->char_pos + last_->char_length;
    DCHECK_IMPLIES(last_ == start_.get(),
                   last_->char_pos == 0 && last_->byte_length == 0);
    // Get more data if needed. We usually won't enter the loop body.
    bool out_of_data = last_ != start_.get() && last_->byte_length == 0;
    {
      RuntimeCallTimerScope scope(stats_,
                                  &RuntimeCallStats::GetMoreDataCallback);
      while (!out_of_data && char_end_pos <= position) {
        Chunk* chunk = source_->GetNextChunk();
        chunk->prev = last_;
        last_->next.SetValue(chunk);
        last_ = chunk;
        char_end_pos += chunk->char_length;
        DCHECK_EQ(char_end_pos, last_->char_pos + last_->char_length);
        out_of_data = (last_->byte_length == 0);
      }
    }
    // Here, we should always have at least one chunk, and we either have the
    // chunk we were looking for, or we're out of data. Also, out_of_data and
    // end_pos are current (and designate whether we have exhausted the stream,
    // and the length of data received so far, respectively).
    DCHECK_NOT_NULL(last_);
    DCHECK_IMPLIES(!out_of_data, position < char_end_pos);
  }

  // Return the chunk containing teh last byte of the char at position.
  // Position is in chars not bytes.
  // If position is behind the end of the stream, nullptr is returned.
  Chunk* SeekToEndOf(size_t position) {
    if (source_) {
      GetMoreDataIfNeeded(position);
    }

    DCHECK_NOT_NULL(current_);
    DCHECK_NOT_NULL(last_);
    // We almost always 'stream', meaning we want data from the next chunk
    if (position >= last_->char_pos) {
      current_ = last_;
      while (position >= current_->char_pos + current_->char_length) {
        Chunk* next = current_->next.Value();
        if (!next) return nullptr;
        last_ = current_ = next;
      }
    } else if (position >= current_->char_pos) {
      while (position >= current_->char_pos + current_->char_length) {
        current_ = current_->next.Value();
        if (!current_) return nullptr;
      }
    } else {
      Chunk* first = start_->next.Value();
      if (first && position < first->char_pos + first->char_length) {
        DCHECK_EQ(first->char_pos, 0);
        current_ = first;
      }
      while (position < current_->char_pos) {
        current_ = current_->prev;
        DCHECK_NOT_NULL(current_);
      }
    }
    DCHECK_LE(current_->char_pos, position);
    DCHECK_LT(position, current_->char_pos + current_->char_length);
    return current_;
  }

  // Return the chunk containing the first byte of the char at position.
  // Position is in chars not bytes.
  // If position is behind the end of the stream, nullptr is returned.
  // This call also guarantees that whole char is available.
  Chunk* SeekToStartOf(size_t position) {
    Chunk* chunk = SeekToEndOf(position);
    if (chunk) {
      while (position < chunk->first_char_start()) {
        chunk = chunk->prev;
        DCHECK_NOT_NULL(chunk);
      }
      current_ = chunk;
    }
    return chunk;
  }

  // Returns next chunk if there is one.
  // This function never blocks/fetches new data.
  Chunk* MoveToNext() {
    DCHECK_NOT_NULL(current_);
    DCHECK_NOT_NULL(last_);
    Chunk* next = current_->next.Value();
    if (next) {
      if (current_ == last_) {
        last_ = next;
      }
      current_ = next;
      // Check for end of the stream sentinel
      if (next->byte_length == 0) {
        return nullptr;
      }
    }
    return next;
  }

 protected:
  std::unique_ptr<ChunkSource> source_;
  RuntimeCallStats* stats_;
  std::shared_ptr<Chunk> start_;
  Chunk* current_;
  Chunk* last_;
};

class OneByteChunkSource : public ChunkSource {
 public:
  explicit OneByteChunkSource(ScriptCompiler::ExternalSourceStream* source)
      : source_(source) {}
  Chunk* GetNextChunk() override {
    const uint8_t* data = nullptr;
    DCHECK_NOT_NULL(source_);
    const size_t byte_len = source_->GetMoreData(&data);
    if (byte_len == 0) {
      delete[] data;
      data = nullptr;
    }
    size_t char_pos = byte_pos;
    byte_pos += byte_len;
    return CreateOneByteChunk(data, byte_len, char_pos);
  }

 private:
  ScriptCompiler::ExternalSourceStream* source_;
  size_t byte_pos = 0;
};

class TwoByteChunkSource : public ChunkSource {
 public:
  explicit TwoByteChunkSource(ScriptCompiler::ExternalSourceStream* source)
      : source_(source) {}
  Chunk* GetNextChunk() override {
    const uint8_t* data = nullptr;
    DCHECK_NOT_NULL(source_);
    const size_t byte_len = source_->GetMoreData(&data);
    if (byte_len == 0) {
      delete[] data;
      data = nullptr;
    }
    bool odd_start = (byte_pos % 2) == 1;
    size_t char_pos = byte_pos / 2;
    byte_pos += byte_len;
    return CreateTwoByteChunk(data, byte_len, char_pos, odd_start);
  }

 private:
  ScriptCompiler::ExternalSourceStream* source_;
  size_t byte_pos = 0;
};

// Chunk source that decodes incoming utf8 chunks if needed.
// Ascii only chunks are kept as one byte chunks.
class Utf8ChunkSource : public ChunkSource {
 public:
  explicit Utf8ChunkSource(ScriptCompiler::ExternalSourceStream* source)
      : source_(source),
        incomplete_char_(unibrow::Utf8::Utf8IncrementalBuffer(0)) {}

 protected:
  size_t ComputeAsciiPrefixLength(const uint8_t* data, size_t byte_length) {
    if (incomplete_char_ != unibrow::Utf8::Utf8IncrementalBuffer(0)) {
      return 0;
    }
    for (size_t i = 0; i < byte_length; ++i) {
      if (data[i] > unibrow::Utf8::kMaxOneByteChar) {
        return i;
      }
    }
    return byte_length;
  }
  size_t ConvertToUtf16(const uint8_t* data, size_t byte_length,
                        size_t ascii_prefix_len, const uint8_t** result) {
    DCHECK_IMPLIES(ascii_prefix_len != 0,
                   incomplete_char_ == unibrow::Utf8::Utf8IncrementalBuffer(0));
    // We get at most 1 character per byte.
    // Only exception is first byte of chunk which may finish incomplete
    // surrogate pair, hence addition of 1.
    uc16* decoded_data = new uc16[byte_length + 1];
    i::CopyCharsUnsigned(decoded_data, data, ascii_prefix_len);
    size_t decoded_len = ascii_prefix_len;
    for (size_t i = ascii_prefix_len; i < byte_length; ++i) {
      unibrow::uchar t =
          unibrow::Utf8::ValueOfIncremental(data[i], &incomplete_char_);
      if (t == unibrow::Utf8::kIncomplete) continue;
      if (V8_LIKELY(t < kUtf8Bom)) {
        decoded_data[decoded_len++] =
            static_cast<uc16>(t);  // The by most frequent case.
      } else if (V8_UNLIKELY(t == kUtf8Bom && is_at_first_char_)) {
        // BOM detected at beginning of the stream. Don't copy it.
        is_at_first_char_ = false;
      } else if (t <= unibrow::Utf16::kMaxNonSurrogateCharCode) {
        decoded_data[decoded_len++] = static_cast<uc16>(t);
      } else {
        decoded_data[decoded_len++] = unibrow::Utf16::LeadSurrogate(t);
        decoded_data[decoded_len++] = unibrow::Utf16::TrailSurrogate(t);
      }
    }
    *result = reinterpret_cast<uint8_t*>(decoded_data);
    return 2 * decoded_len;
  }

  Chunk* GetNextChunk() override {
    const uint8_t* data = nullptr;
    size_t byte_length = 0;
    if (!is_at_end_) {
      byte_length = source_->GetMoreData(&data);
    }
    // end of stream
    if (byte_length == 0) {
      delete[] data;
      is_at_end_ = true;
      unibrow::uchar t =
          unibrow::Utf8::ValueOfIncrementalFinish(&incomplete_char_);
      if (t != unibrow::Utf8::kBufferEmpty) {
        DCHECK(t < unibrow::Utf16::kMaxNonSurrogateCharCode);
        uc16* char_data = new uc16[1];
        char_data[0] = static_cast<uc16>(t);
        return CreateTwoByteChunk(reinterpret_cast<uint8_t*>(char_data), 2,
                                  char_pos++, false);
      }
      return CreateOneByteChunk(nullptr, 0, char_pos);
    }
    size_t ascii_prefix_len = ComputeAsciiPrefixLength(data, byte_length);
    bool is_ascii_only = ascii_prefix_len == byte_length;
    if (V8_LIKELY(is_ascii_only)) {
      is_at_first_char_ = false;
      Chunk* chunk = CreateOneByteChunk(data, byte_length, char_pos);
      char_pos += chunk->char_length;
      return chunk;
    }
    const uint8_t* decoded_data;
    size_t decoded_byte_len =
        ConvertToUtf16(data, byte_length, ascii_prefix_len, &decoded_data);
    delete[] data;
    if (V8_UNLIKELY(decoded_byte_len == 0)) {
      delete[] decoded_data;
      return GetNextChunk();
    }
    is_at_first_char_ = false;
    Chunk* chunk =
        CreateTwoByteChunk(decoded_data, decoded_byte_len, char_pos, false);
    char_pos += chunk->char_length;
    return chunk;
  }

 private:
  ScriptCompiler::ExternalSourceStream* source_;
  unibrow::Utf8::Utf8IncrementalBuffer incomplete_char_;
  bool is_at_first_char_ = true;
  bool is_at_end_ = false;
  size_t char_pos = 0;
};

}  // anonymous namespace

class ExternalStreamingStream : public BufferedUtf16CharacterStream {
 public:
  explicit ExternalStreamingStream(std::unique_ptr<ChunkSource> source,
                                   RuntimeCallStats* stats)
      : chunks_(std::move(source), stats) {}
  ExternalStreamingStream(const ExternalStreamingStream& other)
      : chunks_(other.chunks_) {}
  ExternalStreamingStream* Clone() const {
    return new ExternalStreamingStream(*this);
  }

 protected:
  bool ReadBlock() override;
  size_t FillBuffer(size_t position) override;

  Chunks chunks_;
};

bool ExternalStreamingStream::ReadBlock() {
  size_t position = pos();
  // Find chunk in which the position belongs
  Chunk* chunk = chunks_.SeekToEndOf(position);

  // Out of data? Return false.
  if (!chunk) {
    buffer_cursor_ = buffer_end_ = buffer_start_;
    return false;
  }

  bool odd_start = chunk->first_char_start_offset == 1;

  if (odd_start || chunk->type != Chunk::TWO_BYTE) {
    return BufferedUtf16CharacterStream::ReadBlock();
  }

  // Aligned access is important on MIPS and ARM.
  DCHECK_EQ((reinterpret_cast<uintptr_t>(chunk->data) % 2), 0);

  buffer_start_ = reinterpret_cast<const uint16_t*>(chunk->data);
  buffer_end_ = buffer_start_ + chunk->char_length;
  buffer_pos_ = chunk->char_pos;
  buffer_cursor_ = buffer_start_ + (position - buffer_pos_);
  DCHECK_EQ(position, pos());
  return true;
}

size_t ExternalStreamingStream::FillBuffer(size_t position) {
  size_t copied_bytes = 0;
  Chunk* chunk = chunks_.SeekToStartOf(position);
  // Out of data? Return 0.
  if (!chunk) {
    return 0;
  }
  DCHECK_LE(chunk->first_char_start(), position);
  size_t byte_offset;
  switch (chunk->type) {
    case Chunk::ONE_BYTE:
      byte_offset =
          position - chunk->first_char_start() + chunk->first_char_start_offset;
      break;
    case Chunk::TWO_BYTE:
      byte_offset = 2 * (position - chunk->first_char_start()) +
                    chunk->first_char_start_offset;
      break;
    case Chunk::UNKNOWN:
      UNREACHABLE();
  }
  while (copied_bytes < kBufferSize && chunk) {
    // Stop copying if next chunk could be used directly and at least one char
    // was copied.
    if (chunk->type == Chunk::TWO_BYTE && copied_bytes > 2 &&
        chunk->first_char_start_offset == 0) {
      break;
    }
    size_t bytes_to_copy = 2 * kBufferSize - copied_bytes;
    switch (chunk->type) {
      case Chunk::ONE_BYTE:
        DCHECK_EQ(copied_bytes % 2, 0);
        bytes_to_copy =
            i::Min(bytes_to_copy, 2 * (chunk->byte_length - byte_offset));
        i::CopyCharsUnsigned(buffer_ + copied_bytes / 2,
                             chunk->data + byte_offset, bytes_to_copy / 2);
        break;
      case Chunk::TWO_BYTE:
        bytes_to_copy = i::Min(bytes_to_copy, chunk->byte_length - byte_offset);
        i::MemCopy(reinterpret_cast<uint8_t*>(buffer_) + copied_bytes,
                   chunk->data + byte_offset, bytes_to_copy);
        break;
      case Chunk::UNKNOWN:
        UNREACHABLE();
    }
    copied_bytes += bytes_to_copy;
    byte_offset = 0;
    chunk = chunks_.MoveToNext();
  }
  return copied_bytes / 2;
}

// ----------------------------------------------------------------------------
// ScannerStream: Create stream instances.

Utf16CharacterStream* ScannerStream::For(Handle<String> data) {
  return ScannerStream::For(data, 0, data->length());
}

Utf16CharacterStream* ScannerStream::For(Handle<String> data, int start_pos,
                                         int end_pos) {
  DCHECK(start_pos >= 0);
  DCHECK(start_pos <= end_pos);
  DCHECK(end_pos <= data->length());
  if (data->IsExternalOneByteString()) {
    return new ExternalOneByteStringUtf16CharacterStream(
        Handle<ExternalOneByteString>::cast(data),
        static_cast<size_t>(start_pos), static_cast<size_t>(end_pos));
  } else if (data->IsExternalTwoByteString()) {
    return new ExternalTwoByteStringUtf16CharacterStream(
        Handle<ExternalTwoByteString>::cast(data),
        static_cast<size_t>(start_pos), static_cast<size_t>(end_pos));
  } else {
    // TODO(vogelheim): Maybe call data.Flatten() first?
    return new GenericStringUtf16CharacterStream(
        data, static_cast<size_t>(start_pos), static_cast<size_t>(end_pos));
  }
}

std::unique_ptr<Utf16CharacterStream> ScannerStream::ForTesting(
    const char* data) {
  return ScannerStream::ForTesting(data, strlen(data));
}

std::unique_ptr<Utf16CharacterStream> ScannerStream::ForTesting(
    const char* data, size_t length) {
  return std::unique_ptr<Utf16CharacterStream>(
      new ExternalOneByteStringUtf16CharacterStream(data, length));
}

Utf16CharacterStream* ScannerStream::For(
    ScriptCompiler::ExternalSourceStream* source_stream,
    v8::ScriptCompiler::StreamedSource::Encoding encoding,
    RuntimeCallStats* stats) {
  std::unique_ptr<ChunkSource> source;
  switch (encoding) {
    case v8::ScriptCompiler::StreamedSource::TWO_BYTE:
      source.reset(new TwoByteChunkSource(source_stream));
      break;
    case v8::ScriptCompiler::StreamedSource::ONE_BYTE:
      source.reset(new OneByteChunkSource(source_stream));
      break;
    case v8::ScriptCompiler::StreamedSource::UTF8:
      source.reset(new Utf8ChunkSource(source_stream));
      break;
  }
  DCHECK_NOT_NULL(source.get());
  return new ExternalStreamingStream(std::move(source), stats);
}

}  // namespace internal
}  // namespace v8
