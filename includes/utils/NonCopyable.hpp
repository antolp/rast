//non copiable classes inherit from this
#ifndef RST_NONCOPYABLE_HPP
#define RST_NONCOPYABLE_HPP

namespace rst {

class NonCopyable {
protected:
    NonCopyable() {}
    ~NonCopyable() {}
private:
    NonCopyable(const NonCopyable&);
    NonCopyable& operator=(const NonCopyable&);
};

}

#endif
