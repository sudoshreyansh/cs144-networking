#include "reassembler.hh"
#include "debug.hh"

using namespace std;

void Reassembler::insert( uint64_t first_index, string data, bool is_last_substring )
{
  auto& writer = output_.writer();
  uint64_t available_capacity = writer.available_capacity();
  if ( is_last_substring ) last_index_ = data.size() + first_index;
  if ( next_index_ == last_index_ ) writer.close();

  uint64_t data_start = first_index;
  uint64_t data_end = first_index + data.size();

  if ( data_start < next_index_ ) data_start = next_index_;
  if ( data_end > next_index_ + available_capacity ) data_end = next_index_ + available_capacity;
  if ( data_end <= data_start ) return;

  std::string data_view(data.data() + data_start - first_index, data_end - data_start);
  first_index = data_start;
  int64_t n = data_view.size();

  auto it = pending_bytes_.begin();
  while ( it != pending_bytes_.end() && it->start_index + it->size <= data_start ) it++;

  while ( it != pending_bytes_.end() && it->start_index < data_end && n > 0 ) {
    if ( first_index < it->start_index ) {
      uint64_t chunk_end = std::min(it->start_index, first_index + n);
      uint64_t chunk_size = chunk_end - first_index;

      pending_bytes_.insert(it, {first_index, chunk_size});
      writer.push(std::string_view(data_view.data() + first_index - data_start, chunk_size), first_index - next_index_, true);
    }

    n -= it->start_index + it->size - first_index;
    first_index = it->start_index + it->size;
    it++;
  }

  if ( n > 0 ) {
    pending_bytes_.insert(it, {first_index, static_cast<uint64_t>(n)});
    writer.push(std::string_view(data_view.data() + first_index - data_start, n), first_index - next_index_, true);
  }

  while ( pending_bytes_.size() > 0 ) {
    if ( next_index_ != pending_bytes_.front().start_index ) break;

    next_index_ = pending_bytes_.front().start_index + pending_bytes_.front().size;
    writer.skip(pending_bytes_.front().size);
    pending_bytes_.pop_front();
  }

  if ( next_index_ == last_index_ ) writer.close();
}

// How many bytes are stored in the Reassembler itself?
// This function is for testing only; don't add extra state to support it.
uint64_t Reassembler::count_bytes_pending() const
{
  uint64_t pending = 0;
  for ( const auto& el: pending_bytes_ ) {
    pending += el.size;
  }
  return pending;
}
