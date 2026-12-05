#ifndef _RACK_UNIT_H_
#define _RACK_UNIT_H_

#include <cstddef>
#include <string>
#include <istream>

// Definition of a Rack Unit to avoid confusion with other height definitions.
// 
// A Rack Unit is a standard height of 1.75 inch (44.45 mm).
//
class RackUnit
{
public:
    friend std::istream& operator>> (std::istream& stream, RackUnit& rackUnit);

    RackUnit ();
    RackUnit (size_t value);
    operator int () const;

    // Overload operators
    RackUnit& operator= (int value);
    RackUnit& operator++ ();
    RackUnit operator++ (int);
    RackUnit& operator-- ();
    RackUnit operator-- (int);

private:
    size_t value_;
};

inline RackUnit::RackUnit ()
    :
    value_ {0}
{}

inline RackUnit::RackUnit (size_t value)
    :
    value_ {value}
{}

inline RackUnit::operator int () const
{
    return static_cast<int> (value_);
}

inline RackUnit operator""_ru (unsigned long long value)
{
    return RackUnit (value);
}

inline RackUnit& RackUnit::operator= (int value)
{
    value_ = value;
    return *this;
}

inline RackUnit& RackUnit::operator++ ()
{
    value_++;
    return *this;
}

inline RackUnit RackUnit::operator++ (int)
{
    RackUnit temp = *this;
    ++*this;
    return temp;
}

inline RackUnit& RackUnit::operator-- ()
{
    value_--;
    return *this;
}

inline RackUnit RackUnit::operator-- (int)
{
    RackUnit temp = *this;
    --*this;
    return temp;
}

// Definition of a free function to convert a stream to a RackUnit. This
// operator is used by the iniparser to convert map items to a specific
// type, in our case a RackUnit. The operator reads a size_t value from
// the stream and assigns it to the RackUnit value_ member.
inline std::istream& operator>> (std::istream& stream, RackUnit& rackUnit)
{
    size_t value;

    if (stream >> value)
        rackUnit.value_ = value;

    return stream;
}

#endif // _RACK_UNIT_H_