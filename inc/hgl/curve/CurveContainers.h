#pragma once

#include <hgl/type/ValueArray.h>
#include <hgl/type/ManagedArray.h>

namespace hgl::curve
{
    template<typename T>
    using CurveArray = hgl::ValueArray<T>;

    template<typename T>
    using CurveObjectArray = hgl::ManagedArray<T>;

    class CurveString
    {
    public:
        static constexpr int kCapacity = 256;

    private:
        char data_[kCapacity] = {};

        void CopyFrom(const char *text)
        {
            int i = 0;
            if (text)
            {
                while (i < kCapacity - 1 && text[i] != '\0')
                {
                    data_[i] = text[i];
                    ++i;
                }
            }
            data_[i] = '\0';
        }

    public:
        CurveString() { data_[0] = '\0'; }
        CurveString(const char *text) { CopyFrom(text); }
        CurveString(const CurveString &other) { CopyFrom(other.data_); }

        CurveString &operator=(const CurveString &other)
        {
            if (this != &other)
                CopyFrom(other.data_);
            return *this;
        }

        CurveString &operator=(const char *text)
        {
            CopyFrom(text);
            return *this;
        }

        void Clear() { data_[0] = '\0'; }
        bool IsEmpty() const { return data_[0] == '\0'; }
        const char *c_str() const { return data_; }

        int Length() const
        {
            int len = 0;
            while (len < kCapacity && data_[len] != '\0')
                ++len;
            return len;
        }
    };
}
