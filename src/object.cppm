// What programs hold: objects with holders counted, and each program's table of handles.
export module okal:object;
import okal.library;
import :types;

export namespace okal {

// Counted under the lock.
class Object {
public:
    Object() = default;
    Object(const Object&) = delete;
    Object& operator=(const Object&) = delete;
    virtual ~Object() = default;

    void hold() {
        ++holders_;
    }
    void let_go() {
        if (--holders_ == 0)
            delete this;
    }
    // To a queue: a handle is released, and what was submitted upon it is cancelled.
    virtual void released(Word) {}
    // Whether somebody holds it beside whoever asks.
    bool is_shared() const {
        return holders_ > 1;
    }
private:
    std::uint32_t holders_ = 0;
};

template <class Kind>
class Ref {
public:
    Ref() = default;
    Ref(std::nullptr_t) {}
    explicit Ref(Kind* object) : object_(object) {
        if (object_)
            object_->hold();
    }
    Ref(const Ref& other) : Ref(other.object_) {}
    Ref(Ref&& other) noexcept : object_(std::exchange(other.object_, nullptr)) {}
    template <class Other>
    requires std::derived_from<Other, Kind>
    Ref(const Ref<Other>& other) : Ref(static_cast<Kind*>(other.get())) {}
    Ref& operator=(Ref other) noexcept {
        std::swap(object_, other.object_);
        return *this;
    }
    ~Ref() {
        if (object_)
            object_->let_go();
    }

    Kind* get() const {
        return object_;
    }
    Kind* operator->() const {
        return object_;
    }
    Kind& operator*() const {
        return *object_;
    }
    explicit operator bool() const {
        return object_ != nullptr;
    }
    bool operator==(const Ref& other) const {
        return object_ == other.object_;
    }

    // The same object as the kind it is known to be.
    template <class Other>
    Ref<Other> as() const {
        return Ref<Other>(static_cast<Other*>(object_));
    }
private:
    Kind* object_ = nullptr;
};

template <class Kind, class... Given>
Ref<Kind> made(Given&&... given) {
    return Ref<Kind>(new Kind(std::forward<Given>(given)...));
}

// A handle's number is a place in the table and how often that place was given out before, so a
// handle that was released is known for one.
class Handles {
public:
    Word add(Handle kind, Ref<Object> object);
    // The object, or null where the number is no handle of that kind.
    Object* find(Handle kind, Word number) const;
    template <class Kind>
    Kind* find(Handle kind, Word number) const {
        return static_cast<Kind*>(find(kind, number));
    }
    std::size_t size() const {
        return std::accumulate(count_.begin(), count_.end(), std::size_t{0});
    }
    // Is given each object of that kind.
    template <class Kind>
    void each(Handle kind, const auto& what) const {
        for (std::size_t at = 0, left = count_[std::to_underlying(kind)]; left; ++at)
            if (places_[at].kind == kind)
                what(static_cast<Kind&>(*places_[at].object)), --left;
    }
    // Something was submitted to a queue by this number; whether that was ever so. Whoever ends a
    // handle looks for it in every queue, of which there may be very many.
    void submit(Word number);
    bool was_submitted(Word number) const;
    // What the number was, and it is none any more.
    Ref<Object> remove(Handle kind, Word number);
    void remove_all();
    void remove_all(Handle kind);
private:
    struct Place {
        Handle kind = Handle::none;
        std::uint32_t given : 31 = 0;
        std::uint32_t is_submitted : 1 = false;
        Ref<Object> object;
    };
    static constexpr unsigned kPlaceBits = 24;
    static constexpr std::uint32_t kNone = ~std::uint32_t{0};
    std::uint32_t at(Word number) const;  // or `kNone'
    std::uint32_t at(Handle kind, Word number) const;
    Ref<Object> take(std::uint32_t index);
    // A program may have very many, and no memory is needed for all of them in one piece.
    std::deque<Place> places_;
    std::deque<std::uint32_t> free_;
    std::array<std::uint32_t, 16> count_{};  // of each kind
};

}  // namespace okal
