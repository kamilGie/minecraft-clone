#pragma once
#include <array>

// -----------------------------------------------------------
// WERSJE BAZOWE (Koniec rekurencji)
// -----------------------------------------------------------

// 1. Base Case: Non-Const
template<typename T, size_t N>
T* ArrayGet(std::array<T, N>& arr, int idx) {
    if (idx < 0 || idx >= static_cast<int>(N))
        return nullptr;
    return &arr[idx];
}

// 2. Base Case: Const
template<typename T, size_t N>
const T* ArrayGet(const std::array<T, N>& arr, int idx) {
    if (idx < 0 || idx >= static_cast<int>(N))
        return nullptr;
    return &arr[idx];
}

// -----------------------------------------------------------
// WERSJE REKURENCYJNE
// -----------------------------------------------------------

// 3. Recursive: Non-Const
template<typename T, size_t N, typename... Indices>
auto ArrayGet(std::array<T, N>& arr, int idx, Indices... indices) {
    // Sprawdzenie zakresu dla bieżącego wymiaru
    if (idx < 0 || idx >= static_cast<int>(N)) {
        // Musimy zwrócić nullptr rzutowany na typ, który zwróciłaby rekurencja
        // (aby typy w obu gałęziach return były zgodne)
        using ReturnType = decltype(ArrayGet(arr[0], indices...));
        return static_cast<ReturnType>(nullptr);
    }
    // Zejście głębiej
    return ArrayGet(arr[idx], indices...);
}

// 4. Recursive: Const
template<typename T, size_t N, typename... Indices>
auto ArrayGet(const std::array<T, N>& arr, int idx, Indices... indices) {
    if (idx < 0 || idx >= static_cast<int>(N)) {
        using ReturnType = decltype(ArrayGet(arr[0], indices...));
        return static_cast<ReturnType>(nullptr);
    }
    return ArrayGet(arr[idx], indices...);
}
