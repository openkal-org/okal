module okal;
import okal.library;
import :object;
import :types;

namespace okal {

Word Handles::add(Handle kind, Ref<Object> object) {
    std::uint32_t index = 0;
    if (free_.empty()) {
        index = static_cast<std::uint32_t>(places_.size());
        places_.emplace_back();
    } else {
        index = free_.back();
        free_.pop_back();
    }
    Place& place = places_[index];
    place.kind = kind;
    place.object = std::move(object);
    ++place.given;
    place.is_submitted = false;
    ++count_[std::to_underlying(kind)];
    return static_cast<Word>(Size{place.given} << kPlaceBits | (index + 1));
}

std::uint32_t Handles::at(Word number) const {
    const Size index = (as_size(number) & ((Size{1} << kPlaceBits) - 1)) - 1;
    if (index >= places_.size())
        return kNone;
    const Place& place = places_[index];
    if (place.kind == Handle::none || place.given != as_size(number) >> kPlaceBits)
        return kNone;
    return static_cast<std::uint32_t>(index);
}

std::uint32_t Handles::at(Handle kind, Word number) const {
    const std::uint32_t index = at(number);
    return index != kNone && places_[index].kind == kind ? index : kNone;
}

void Handles::submit(Word number) {
    if (const std::uint32_t index = at(number); index != kNone)
        places_[index].is_submitted = true;
}

bool Handles::was_submitted(Word number) const {
    const std::uint32_t index = at(number);
    return index != kNone && places_[index].is_submitted;
}

Object* Handles::find(Handle kind, Word number) const {
    const std::uint32_t index = at(kind, number);
    return index == kNone ? nullptr : places_[index].object.get();
}

Ref<Object> Handles::take(std::uint32_t index) {
    Place& place = places_[index];
    --count_[std::to_underlying(place.kind)];
    place.kind = Handle::none;
    free_.push_back(index);
    return std::exchange(place.object, {});
}

Ref<Object> Handles::remove(Handle kind, Word number) {
    const std::uint32_t index = at(kind, number);
    return index == kNone ? Ref<Object>() : take(index);
}

void Handles::remove_all(Handle kind) {
    for (std::uint32_t index = 0; count_[std::to_underlying(kind)]; ++index)
        if (places_[index].kind == kind)
            take(index);
}

// An object that goes may look for another here, and finds none.
void Handles::remove_all() {
    const std::deque<Place> gone = std::exchange(places_, {});
    free_.clear();
    count_ = {};
}

}  // namespace okal
