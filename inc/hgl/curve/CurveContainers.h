#pragma once

#include <hgl/platform/Platform.h>
#include <hgl/type/MemoryUtil.h>
#include <hgl/type/ObjectUtil.h>
#include <cstddef>
#include <cstdint>

namespace hgl::curve
{
    /// 曲线模块自带的轻量数组，避免 CMMath 反向依赖 CMCore 的 HGL 容器。
    /// 仅用于平凡的曲线 POD 节点/采样数据，内存由 HGL 分配器管理。
    template<typename T>
    class CurveArray
    {
    private:
        T *items_ = nullptr;
        int count_ = 0;
        int capacity_ = 0;

        bool Grow(const int needed)
        {
            if (needed <= capacity_)
                return true;
            if (needed < 0)
                return false;

            int next_capacity = capacity_ > 0 ? capacity_ * 2 : 8;
            if (next_capacity < needed)
                next_capacity = needed;

            T *next = static_cast<T *>(hgl_malloc(sizeof(T) * static_cast<size_t>(next_capacity)));
            if (!next)
                return false;

            if (items_ && count_ > 0)
                hgl::mem_copy(next, items_, static_cast<size_t>(count_));
            if (items_)
                hgl_free(items_);

            items_ = next;
            capacity_ = next_capacity;
            return true;
        }

    public:
        using ValueType = T;

        CurveArray() = default;

        CurveArray(const CurveArray &other)
        {
            *this = other;
        }

        CurveArray(CurveArray &&other) noexcept
            : items_(other.items_), count_(other.count_), capacity_(other.capacity_)
        {
            other.items_ = nullptr;
            other.count_ = 0;
            other.capacity_ = 0;
        }

        CurveArray &operator=(const CurveArray &other)
        {
            if (this == &other)
                return *this;
            if (other.count_ <= 0)
            {
                count_ = 0;
                return *this;
            }
            if (!Resize(other.count_))
                return *this;
            hgl::mem_copy(items_, other.items_, static_cast<size_t>(other.count_));
            return *this;
        }

        CurveArray &operator=(CurveArray &&other) noexcept
        {
            if (this == &other)
                return *this;
            ClearAndDeallocate();
            items_ = other.items_;
            count_ = other.count_;
            capacity_ = other.capacity_;
            other.items_ = nullptr;
            other.count_ = 0;
            other.capacity_ = 0;
            return *this;
        }

        ~CurveArray()
        {
            ClearAndDeallocate();
        }

        int GetAllocCount() const { return capacity_; }
        int GetCount() const { return count_; }
        bool IsEmpty() const { return count_ == 0; }
        bool empty() const { return count_ == 0; }
        size_t size() const { return static_cast<size_t>(count_); }
        size_t GetTotalBytes() const { return static_cast<size_t>(count_) * sizeof(T); }

        T *GetData() { return count_ > 0 ? items_ : nullptr; }
        const T *GetData() const { return count_ > 0 ? items_ : nullptr; }

        T *begin() { return count_ > 0 ? items_ : nullptr; }
        const T *begin() const { return count_ > 0 ? items_ : nullptr; }
        T *end() { return count_ > 0 ? items_ + count_ : nullptr; }
        const T *end() const { return count_ > 0 ? items_ + count_ : nullptr; }

        T &operator[](const int index) { return items_[index]; }
        const T &operator[](const int index) const { return items_[index]; }

        void Clear()
        {
            count_ = 0;
        }

        void ClearAndDeallocate()
        {
            if (items_)
                hgl_free(items_);
            items_ = nullptr;
            count_ = 0;
            capacity_ = 0;
        }

        bool Reserve(const int wanted)
        {
            if (wanted <= 0)
                return true;
            return Grow(wanted);
        }

        bool Resize(const int new_count)
        {
            if (new_count < 0)
                return false;
            if (new_count > capacity_ && !Grow(new_count))
                return false;

            for (int i = count_; i < new_count; ++i)
                items_[i] = T{};
            count_ = new_count;
            return true;
        }

        T *Add()
        {
            const int index = count_;
            if (!Resize(count_ + 1))
                return nullptr;
            return &items_[index];
        }

        int Add(const T &value)
        {
            const int index = count_;
            if (!Resize(count_ + 1))
                return -1;
            items_[index] = value;
            return index;
        }

        int Add(const T *data, const int number)
        {
            if (!data || number <= 0)
                return -1;
            const int start = count_;
            if (!Resize(start + number))
                return -1;
            hgl::mem_copy(items_ + start, data, static_cast<size_t>(number));
            return start;
        }

        int Add(const CurveArray &other)
        {
            return Add(other.GetData(), other.GetCount());
        }

        bool Delete(const int start, const int number = 1)
        {
            if (start < 0 || number < 0 || start + number > count_)
                return false;
            if (number == 0)
                return true;
            const int tail = count_ - (start + number);
            if (tail > 0)
                hgl::mem_move(items_ + start, items_ + start + number, static_cast<size_t>(tail));
            count_ -= number;
            return true;
        }

        bool DeleteSwap(const int index)
        {
            if (index < 0 || index >= count_)
                return false;
            if (index != count_ - 1)
                items_[index] = items_[count_ - 1];
            --count_;
            return true;
        }

        void Swap(const int a, const int b)
        {
            if (a < 0 || a >= count_ || b < 0 || b >= count_ || a == b)
                return;
            const T temp = items_[a];
            items_[a] = items_[b];
            items_[b] = temp;
        }
    };

    /// 管理非平凡曲线对象（文档槽位/历史快照）的所有权指针数组。
    template<typename T>
    class CurveObjectArray
    {
    private:
        T **items_ = nullptr;
        int count_ = 0;
        int capacity_ = 0;

        bool EnsureCapacity(const int needed)
        {
            if (needed <= capacity_)
                return true;
            if (needed < 0)
                return false;

            int next_capacity = capacity_ > 0 ? capacity_ * 2 : 8;
            if (next_capacity < needed)
                next_capacity = needed;

            T **next = static_cast<T **>(hgl_malloc(sizeof(T *) * static_cast<size_t>(next_capacity)));
            if (!next)
                return false;

            if (items_ && count_ > 0)
                hgl::mem_copy(next, items_, static_cast<size_t>(count_));
            if (items_)
                hgl_free(items_);

            items_ = next;
            capacity_ = next_capacity;
            return true;
        }

        void DestroyAt(const int index)
        {
            if (index < 0 || index >= count_ || !items_[index])
                return;
            hgl::destroy_at(items_[index]);
            hgl::deallocate_raw_memory(items_[index]);
            items_[index] = nullptr;
        }

    public:
        CurveObjectArray() = default;
        CurveObjectArray(const CurveObjectArray &) = delete;
        CurveObjectArray &operator=(const CurveObjectArray &) = delete;

        CurveObjectArray(CurveObjectArray &&other) noexcept
            : items_(other.items_), count_(other.count_), capacity_(other.capacity_)
        {
            other.items_ = nullptr;
            other.count_ = 0;
            other.capacity_ = 0;
        }

        CurveObjectArray &operator=(CurveObjectArray &&other) noexcept
        {
            if (this == &other)
                return *this;
            ClearAndDeallocate();
            items_ = other.items_;
            count_ = other.count_;
            capacity_ = other.capacity_;
            other.items_ = nullptr;
            other.count_ = 0;
            other.capacity_ = 0;
            return *this;
        }

        ~CurveObjectArray()
        {
            ClearAndDeallocate();
        }

        int GetCount() const { return count_; }
        int GetAllocCount() const { return capacity_; }
        bool IsEmpty() const { return count_ == 0; }

        T *operator[](const int index) const
        {
            return index >= 0 && index < count_ ? items_[index] : nullptr;
        }

        T *At(const int index) const
        {
            return index >= 0 && index < count_ ? items_[index] : nullptr;
        }

        T *Create()
        {
            if (!EnsureCapacity(count_ + 1))
                return nullptr;
            T *object = hgl::allocate_raw_memory<T>(1);
            if (!object)
                return nullptr;
            hgl::construct_at(object);
            items_[count_++] = object;
            return object;
        }

        T *Create(const T &value)
        {
            if (!EnsureCapacity(count_ + 1))
                return nullptr;
            T *object = hgl::allocate_raw_memory<T>(1);
            if (!object)
                return nullptr;
            hgl::construct_at_copy(object, value);
            items_[count_++] = object;
            return object;
        }

        bool Add(T *object)
        {
            if (!object || !EnsureCapacity(count_ + 1))
                return false;
            items_[count_++] = object;
            return true;
        }

        bool DeleteAt(const int index)
        {
            if (index < 0 || index >= count_)
                return false;
            DestroyAt(index);
            const int tail = count_ - index - 1;
            if (tail > 0)
                hgl::mem_move(items_ + index, items_ + index + 1, static_cast<size_t>(tail));
            --count_;
            return true;
        }

        bool Resize(const int new_count)
        {
            if (new_count < 0)
                return false;
            if (new_count < count_)
            {
                for (int i = new_count; i < count_; ++i)
                    DestroyAt(i);
                count_ = new_count;
                return true;
            }
            if (new_count > capacity_ && !EnsureCapacity(new_count))
                return false;
            for (int i = count_; i < new_count; ++i)
                items_[i] = nullptr;
            count_ = new_count;
            return true;
        }

        void Clear()
        {
            for (int i = 0; i < count_; ++i)
                DestroyAt(i);
            count_ = 0;
        }

        void ClearAndDeallocate()
        {
            Clear();
            if (items_)
                hgl_free(items_);
            items_ = nullptr;
            capacity_ = 0;
        }
    };

    /// 无动态分配的诊断字符串，供曲线交换结果携带简短错误信息。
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
}//namespace hgl::curve
