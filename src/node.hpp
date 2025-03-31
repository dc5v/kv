#pragma once

#include <cstdint>
#include <stdexcept>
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

    inline vector<Path> str_parse_to_paths( const string& path, const bool is_tolerant = false )
    {
      if ( path == "." || path.empty() )
      {
        return {};
      }

      string current;
      bool in_bracket = false;
      vector<Path> paths;

      for ( size_t i = 0; i < path.length(); ++i )
      {
        char c = path[i];

        if ( c == '[' )
        {
          if ( in_bracket && !is_tolerant )
          {
            throw runtime_error( "FAILED TO PARSE STRING TO PATH: BAD [ - " + to_string( i ) );
          }

          if ( in_bracket && is_tolerant )
          {
            current += c;
            continue;
          }

          if ( !current.empty() )
          {
            paths.push_back( Path( current ) );
            current.clear();
          }

          in_bracket = true;
        }
        else if ( c == ']' )
        {
          if ( in_bracket )
          {
            if ( current.empty() )
            {
              paths.push_back( Path() );
            }
            else
            {
              try
              {
                int64_t index = stoll( current );
                paths.push_back( Path( index ) );
              }
              catch ( ... )
              {
                if ( is_tolerant )
                {
                  paths.push_back( Path( current ) );
                }
                else
                {
                  throw runtime_error( "FAILED TO PARSE STRING TO PATH: BAD ARRAY INDEX - " + current );
                }
              }
            }

            current.clear();
            in_bracket = false;
          }
          else
          {
            if ( !is_tolerant )
            {
              throw runtime_error( "FAILED TO PARSE STRING TO PATH: BAD ] - " + to_string( i ) );
            }

            current += c;
          }
        }
        else if ( c == '.' && !in_bracket )
        {
          if ( !current.empty() )
          {
            paths.push_back( Path( current ) );
            current.clear();
          }
        }
        else
        {
          current += c;
        }
      }

      if ( in_bracket && !is_tolerant )
      {
        throw runtime_error( "FAILED TO PARSE STRING TO PATH: NO CLOSE [" );
      }

      if ( !current.empty() )
      {
        if ( in_bracket && is_tolerant )
        {
          try
          {
            int64_t index = stoll( current );
            paths.push_back( Path( index ) );
          }
          catch ( ... )
          {
            paths.push_back( Path( current ) );
          }
        }
        else
        {
          paths.push_back( Path( current ) );
        }
      }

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
