#ifndef CTC__UTILITY__HPP
#define CTC__UTILITY__HPP

#include "base.hpp"

namespace ctc {

namespace detail {

// binary search over the sorted containers' storage. KeyOf projects an
// element to its key (identity for sets, .first for maps).
template <typename Compare, typename Node, typename K, typename KeyOf>
constexpr size_t lower_bound_index(const Node * data, size_t size, const K & key, const KeyOf & key_of) noexcept {
	size_t low{0};
	size_t high{size};
	while (low < high) {
		const size_t mid = low + (high - low) / 2;
		if (Compare{}(key_of(data[mid]), key)) {
			low = mid + 1;
		} else {
			high = mid;
		}
	}
	return low;
}

template <typename Compare, typename Node, typename K, typename KeyOf>
constexpr size_t upper_bound_index(const Node * data, size_t size, const K & key, const KeyOf & key_of) noexcept {
	size_t low{0};
	size_t high{size};
	while (low < high) {
		const size_t mid = low + (high - low) / 2;
		if (!Compare{}(key, key_of(data[mid]))) {
			low = mid + 1;
		} else {
			high = mid;
		}
	}
	return low;
}

} // namespace detail

} // namespace ctc

#endif
