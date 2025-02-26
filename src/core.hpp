#pragma once

#include <map>
#include <regex>
#include <string>
#include <variant>
#include <vector>

#include "util.hpp"

using namespace std;

namespace kv
{
  // VARIANT VALUE
  // =============
  //
  class Value
  {
  private:
    static bool is_numeric_str( const string& str )
    {
      if ( str.empty() )
        return false;

      regex number_regex( R"(^[+-]?(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?$)" );
      return regex_match( str, number_regex );
    }

    static Value to_num_value( const string& str )
    {
      if ( str.find( '.' ) != string::npos || str.find( 'e' ) != string::npos || str.find( 'E' ) != string::npos )
      {
        return Value( stod( str ) );
      }
      else
      {
        try
        {
          int64_t val = stoll( str );
          return Value( val );
        }
        catch ( ... )
        {
          return Value( stod( str ) );
        }
      }
    }

  public:
    using Null = nullptr_t;
    using Bool = bool;
    using Int = int64_t;
    using Float = double;
    using String = string;
    using Array = vector<Value>;
    using Object = map<string, Value>;
    using ValueType = variant<Null, Bool, Int, Float, String, Array, Object>;

    ValueType data;
    Value() : data( nullptr ) {}

    Value( int64_t i ) : data( i ) {}
    Value( int i ) : data( static_cast<Int>( i ) ) {}
    Value( double d ) : data( d ) {}
    Value( bool b ) : data( b ) {}

    Value( const string& s ) : data( s ) {}
    Value( const char* s ) : data( string( s ) ) {}

    Value( nullptr_t ) : data( nullptr ) {}
    Value( const Array& a ) : data( a ) {}
    Value( const Object& o ) : data( o ) {}

    bool is_null() const
    {
      return holds_alternative<Null>( data );
    }

    bool is_bool() const
    {
      return holds_alternative<Bool>( data );
    }

    bool is_int() const
    {
      return holds_alternative<Int>( data );
    }

    bool is_float() const
    {
      return holds_alternative<Float>( data );
    }

    bool is_number() const
    {
      return is_int() || is_float();
    }

    bool is_string() const
    {
      return holds_alternative<String>( data );
    }

    bool is_array() const
    {
      return holds_alternative<Array>( data );
    }

    bool is_object() const
    {
      return holds_alternative<Object>( data );
    }

    string type_name_str() const
    {
      if ( is_null() )
      {
        return "null";
      }
      else if ( is_bool() )
      {
        return "boolean";
      }
      else if ( is_number() )
      {
        return "number";
      }
      else if ( is_string() )
      {
        return "string";
      }
      else if ( is_array() )
      {
        return "array";
      }
      else if ( is_object() )
      {
        return "object";
      }
      else
      {
        return "undefined";
      }
    }

    static Value str_to_value( const string& src, const string& type_hint = "" )
    {
      String str = src;
      String type = type_hint;

      str = util::str_trim( ( kv::util::str_to_lower( kv::util::str_trim( str ) ) ) );
      type = util::str_trim( ( kv::util::str_to_lower( kv::util::str_trim( type ) ) ) );

      if ( type == "null" )
      {
        return Value( nullptr );
      }
      else if ( type == "string" )
      {
        return Value( src );
      }
      else if ( type == "boolean" )
      {
        string lower = kv::util::str_to_lower( kv::util::str_trim( src ) );
        return Value( lower == "true" || lower == "1" || lower == "yes" );
      }
      else if ( type == "number" )
      {
        return to_num_value( src );
      }
      else
      {
        if ( src == "true" )
        {
          return Value( true );
        }
        if ( src == "false" )
        {
          return Value( false );
        }
        else if ( is_numeric_str( src ) )
        {
          return to_num_value( src );
        }
      }

      return Value( src );
    }
  };
} // namespace kv
