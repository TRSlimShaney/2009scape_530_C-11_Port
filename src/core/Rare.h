#ifndef RT4_CORE_RARE_H
#define RT4_CORE_RARE_H

#include <memory>

namespace rt4 {

// Members that few objects need, so that the others don't have to have room for them: until one of them is changed they
// read as those of a new T.
template <typename T>
class Rare {
public:
    const T& operator*() const { return own_ != nullptr ? *own_ : none(); }
    const T* operator->() const { return &**this; }

    T& edit() {
        if (own_ == nullptr) own_.reset(new T());
        return *own_;
    }
    // Whether that changed it
    template <typename Value, typename Given> bool set(Value T::* member, const Given& given) {
        const Value value(given);
        if ((**this).*member == value) return false;
        edit().*member = value;
        return true;
    }

private:
    std::unique_ptr<T> own_;

    static const T& none() {
        static const T instance = T();
        return instance;
    }
};

} // namespace rt4

#endif
