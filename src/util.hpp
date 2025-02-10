#pragma once

#include <algorithm>
#include <cctype>
#include <chrono>
#include <random>
#include <string>
#include <vector>
#include <unistd.h>
#include <sys/select.h>

using namespace std;

namespace kv
{
  namespace util
  {
    inline bool str_starts_with( const string& str, const string& prefix )
    {
      if ( str.length() < prefix.length() )
      {
        return false;
      }

      return str.compare( 0, prefix.length(), prefix ) == 0;
    }

    inline bool str_ends_with( const string& str, const string& suffix )
    {
      if ( str.length() < suffix.length() )
      {
        return false;
      }

      return str.compare( str.length() - suffix.length(), suffix.length(), suffix ) == 0;
    }

    inline string str_trim( const string& str )
    {
      size_t first = str.find_first_not_of( " \t\n\r" );
      if ( first == string::npos )
      {
        return "";
      }

      size_t last = str.find_last_not_of( " \t\n\r" );
      return str.substr( first, last - first + 1 );
    }

    inline string str_to_lower( const string& str )
    {
      string result = str;
      transform( result.begin(), result.end(), result.begin(), ::tolower );
      return result;
    }

    inline long long epoch_ns()
    {
      return chrono::duration_cast<chrono::nanoseconds>( chrono::system_clock::now().time_since_epoch() ).count();
    }

  } // namespace util
} // namespace kv
