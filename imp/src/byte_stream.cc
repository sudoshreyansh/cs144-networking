#include "byte_stream.hh"
#include "debug.hh"
#include <cstring>

using namespace std;

ByteStream::ByteStream( uint64_t capacity ) : capacity_( capacity ), buf_(), start_(0) {
  buf_.resize(capacity);
}

// Push data to stream, but only as much as available capacity allows.
void Writer::push( string_view data, uint64_t with_skip, bool ignore_counters )
{
  if ( is_closed_ ) return;

  uint64_t available_cap = available_capacity() - with_skip;
  uint64_t n = data.size();
  n = std::min(n, available_cap);
  if ( n == 0 ) return;

  auto end = (start_ + num_bytes_ + with_skip) % capacity_;
  uint64_t bytes_to_write = std::min(n, capacity_ - end);
  std::memcpy(buf_.data() + end, data.data(), bytes_to_write);

  if ( n > bytes_to_write ) {
    std::memcpy(buf_.data(), data.data() + bytes_to_write, n - bytes_to_write);
  }

  if (!ignore_counters) {
    total_bytes_pushed_ += n;
    num_bytes_ += n;
  }
}

void Writer::skip( uint64_t count ) {
  count = std::min(capacity_ - num_bytes_, count);
  total_bytes_pushed_ += count;
  num_bytes_ += count;
}

// Signal that the stream has reached its ending. Nothing more will be written.
void Writer::close()
{
  is_closed_ = true;
}

// Has the stream been closed?
bool Writer::is_closed() const
{
  return is_closed_;
}

// How many bytes can be pushed to the stream right now?
uint64_t Writer::available_capacity() const
{
  return capacity_ - num_bytes_;
}

// Total number of bytes cumulatively pushed to the stream
uint64_t Writer::bytes_pushed() const
{
  return total_bytes_pushed_;
}

// Peek at the next bytes in the buffer -- ideally as many as possible.
// It's not required to return a string_view of the *whole* buffer, but
// if the peeked string_view is only one byte at a time, it will probably force
// the caller to do a lot of extra work.
string_view Reader::peek() const
{
  return std::string_view(buf_.data() + start_, std::min(num_bytes_, capacity_ - start_));
}

// Remove `len` bytes from the buffer.
void Reader::pop( uint64_t len )
{
  len = std::min(len, num_bytes_);

  start_ = (start_ + len) % capacity_;
  total_bytes_popped_ += len;
  num_bytes_ -= len;
}

// Is the stream finished (closed and fully popped)?
bool Reader::is_finished() const
{
  return num_bytes_ == 0 && is_closed_;
}

// Number of bytes currently buffered (pushed and not popped)
uint64_t Reader::bytes_buffered() const
{
  return num_bytes_;
}

// Total number of bytes cumulatively popped from stream
uint64_t Reader::bytes_popped() const
{
  return total_bytes_popped_;
}
