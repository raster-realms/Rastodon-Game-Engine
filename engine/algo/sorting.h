#ifndef ENGINE_ALGO_SORTING_H_
#define ENGINE_ALGO_SORTING_H_

#include "../math.h"

namespace algo { namespace sorting {

  template<typename T> void insertion_sort(T* arr, T* begin, T* end)
  {
    //Get the left and the right index of the subarray to be sorted
    int left = begin - arr;
    int right = end - arr;
  
    for (int i= left+1; i <= right; i++)
    {
      T key = arr[i];
      int j = i-1;

      /*
        Move elements of arr[0..i-1], that are
        greater than key, to one position ahead
        of their current position.
      */
      while(j >= left && arr[j] > key)
      {
        arr[j+1] = arr[j];
        j = j-1;
      }
      arr[j+1] = key;
    }

    return;
  }

  //A function to parition the array and return the partition point
  template<typename T> T* partition(T* arr, int low, int high)
  {
    T pivot = arr[high];//pivot
    int i = (low - 1);//index of smaller element

    for (int j = low; j <= high- 1; j++)
    {
      //If current element is smaller than or equal to pivot
      if (arr[j] <= pivot)
      {
        //increment index of smaller element
        i++;
        math::swap(arr[i], arr[j]);
      }
    }
    math::swap(arr[i + 1], arr[high]);
    return (arr + i + 1);
  }

  //A function that find the middle of the values pointed by the pointers a, b, c and return that pointer
  template<typename T> T* median(T* a, T* b, T* c)
  {
    if (*a < *b)
    {
      if (*b < *c)
        return (b);

      return (*a < *c) ? c : a;
    }

    if (*a < *c)
      return (a);

    return (*b < *c) ? c : b;
  }

  //introsort with recursion - not recomended for really large arrays!!!
  template<typename T> void quicksort(T* arr, T* begin, T* end)
  {
    //count the number of elements
    int size = end - begin;

    //if partition size is low then do insertion sort
    if (size< 16)
    {
      insertion_sort(arr, begin, end);
      return;
    }

    //else use a median-of-three concept to find a good pivot
    T* pivot = median(begin, begin+size/2, end);

    //move the pivot's value to the end, where partition expects it
    math::swap(*pivot, *end);

    //perform quick Sort
    T* partitionPoint = partition(arr, begin-arr, end-arr);
    quicksort(arr, begin, partitionPoint-1);
    quicksort(arr, partitionPoint + 1, end);

    return;
  }

} }
#endif