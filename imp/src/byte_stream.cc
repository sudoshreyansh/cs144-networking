#include "byte_stream.hh"
#include "debug.hh"

using namespace std;

ByteStream::ByteStream( uint64_t capacity ) : capacity_( capacity ), buf_() {
  buf_.resize(capacity);
  start_ = 0;
  end_ = 0;
  is_closed_ = false;
}

// Push data to stream, but only as much as available capacity allows.
void Writer::push( string data )
{
  if ( is_closed_ ) return;

  uint64_t available_cap = available_capacity();
  uint64_t n = data.size();
  n = std::min(n, available_cap);
  if ( n == 0 ) return;

  uint64_t bytes_to_write = std::min(available_cap, capacity_ - end_);
  std::memcpy(static_cast<void*>(buf_.data() + end_), static_cast<void*>(data.data()), bytes_to_write);
  n -= bytes_to_write;
  total_bytes_pushed_ += bytes_to_write;

  if ( n > 0 ) {
    std::memcpy(static_cast<void*>(buf_.data()), static_cast<void*>(data.data() + bytes_to_write), n);
    total_bytes_pushed_ += n;
  }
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
  return (start_ - end_ + capacity_) % capacity_;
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
  auto available_bytes = bytes_buffered();
  return std::string_view(buf_.data() + start_, std::min(available_bytes, capacity_ - start_));
}

// Remove `len` bytes from the buffer.
void Reader::pop( uint64_t len )
{
  len = std::min(len, bytes_buffered());

  uint64_t og_start = start_;
  start_ = (start_ + len) % capacity_;
  total_bytes_popped_ += (start_ - og_start + capacity_) % capacity_;
}

// Is the stream finished (closed and fully popped)?
bool Reader::is_finished() const
{
  return bytes_buffered == 0 && is_closed_;
}

// Number of bytes currently buffered (pushed and not popped)
uint64_t Reader::bytes_buffered() const
{
  return (end_ - start_ + capacity_) % capacity_;
}

// Total number of bytes cumulatively popped from stream
uint64_t Reader::bytes_popped() const
{
  return total_bytes_popped_;
}
