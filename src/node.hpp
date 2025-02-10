#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "constants.hpp"

using namespace std;

namespace kv
{
  namespace node
  {
    struct Path
    {
      // clang-format off

      constants::PATH_TYPE type;
      string key;
      int64_t index;

      Path( const string& k ) : type( constants::PATH_TYPE::KEY ), key( k ), index( 0 ) {}
      Path( int64_t i ) : type( constants::PATH_TYPE::ARRAY ), key( "" ), index( i ) {}
      Path() : type( constants::PATH_TYPE::OBJECT ), key( "" ), index( 0 ) {}
      // clang-format on
    };

    inline vector<Path> str_to_paths( const string& path_str, const bool is_tolerant = false )
    {
      if ( path_str == "." || path_str.empty() )
      {
        return {};
      }

      string current;
      bool in_bracket = false;
      vector<Path> paths;

      return paths;
    }

    inline int64_t normalize_index( int64_t index, size_t array_size )
    {
      if ( index < 0 )
      {
        return static_cast<int64_t>( array_size ) + index;
      }

      return index;
    }
  } // namespace node
} // namespace kv
