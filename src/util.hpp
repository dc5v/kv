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

    inline vector<string> str_split( const string& str, const string& delimiter )
    {
      vector<string> tokens;
      if ( delimiter.empty() )
      {
        tokens.push_back( str );
        return tokens;
      }

      size_t start = 0;
      size_t end = str.find( delimiter );

      while ( end != string::npos )
      {
        tokens.push_back( str.substr( start, end - start ) );
        start = end + delimiter.length();
        end = str.find( delimiter, start );
      }

      tokens.push_back( str.substr( start ) );

      return tokens;
    }

    inline string str_to_lower( const string& str )
    {
      string result = str;
      transform( result.begin(), result.end(), result.begin(), ::tolower );
      return result;
    }

    inline string str_to_upper( const string& str )
    {
      string result = str;
      transform( result.begin(), result.end(), result.begin(), ::toupper );
      return result;
    }
    

    inline string str_escape_tab( const string& str )
    {
      string result;

      for ( char c : str )
      {
        if ( c == '\t' )
        {
          result += "\\t";
        }
        else
        {
          result += c;
        }
      }
      return result;
    }

    inline long long epoch_ns()
    {
      return chrono::duration_cast<chrono::nanoseconds>( chrono::system_clock::now().time_since_epoch() ).count();
    }

    inline string generate_tmp_filename( const string& ext )
    {
      random_device rd;
      mt19937 gen( rd() );
      uniform_int_distribution<> dis( 0, 999999 );

      string filename;
      int counter = 0;
      do
      {

        string suffix = counter > 0 ? "-" + to_string( ++counter ) : "";
        filename = "/tmp/kv-" + to_string( epoch_ns() ) + "-" + to_string( dis( gen ) ) + suffix + "." + ext;

      } while ( access( filename.c_str(), F_OK ) == 0 );

      return filename;
    }

    inline bool is_stdin()
    {
      fd_set fds;

      FD_ZERO( &fds );
      FD_SET( STDIN_FILENO, &fds );
      struct timeval timeout = { 0, 0 };

      return select( STDIN_FILENO + 1, &fds, nullptr, nullptr, &timeout ) > 0;
    }
    
  } // namespace util
} // namespace kv
