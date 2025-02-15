#include <cassert>
#include <cstdio>
#include <iostream>
#include "../src/io.hpp"

using namespace kv;
using namespace kv::io;
using namespace std;

int main()
{
  cout << "- test_check_yaml_ext" << endl;
  assert( check_yaml_ext( "data.yaml" ) && "check_yaml_ext1" );
  assert( check_yaml_ext( "data.yml" ) && "check_yaml_ext2" );
  assert( !check_yaml_ext( "data.json" ) && "check_yaml_ext3" );
  assert( !check_yaml_ext( "data.dat" ) && "check_yaml_ext4" );
  cout << "OK: test_check_yaml_ext" << endl;

  cout << "- test_check_json_ext" << endl;
  assert( check_json_ext( "data.json" ) && "check_json_ext" );
  assert( !check_json_ext( "data.yaml" ) && "check_json_ext2" );
  assert( !check_json_ext( "data.txt" ) && "check_json_ext3" );
  cout << "OK: test_check_json_ext" << endl;

  Value null_val( nullptr );
  Value bool_val( true );
  Value int_val( static_cast<int64_t>( 42 ) );
  Value float_val( 3.14 );
  Value str_val( "hello" );

  cout << "- value_to_yaml" << endl;
  // NULL
  assert( yaml_to_value( value_to_yaml( null_val ) ).is_null() && "YML-NULL" );
  // BOOL
  assert( yaml_to_value( value_to_yaml( bool_val ) ).is_bool() && "YML-BOOL" );
  assert( get<bool>( yaml_to_value( value_to_yaml( bool_val ) ).data ) == true && "YML-BOOL2" );
  // INT
  assert( yaml_to_value( value_to_yaml( int_val ) ).is_int() && "YML-INT" );
  assert( get<int64_t>( yaml_to_value( value_to_yaml( int_val ) ).data ) == 42 && "YML-INT2" );
  // FLOAT
  assert( yaml_to_value( value_to_yaml( float_val ) ).is_float() && "YML-FLOAT" );
  assert( abs( get<double>( yaml_to_value( value_to_yaml( float_val ) ).data ) - 3.14 ) < 0.0001 && "YML-FLOAT2" );
  // STRING
  assert( yaml_to_value( value_to_yaml( str_val ) ).is_string() && "YML-STRING" );
  assert( get<string>( yaml_to_value( value_to_yaml( str_val ) ).data ) == "hello" && "YML-STRING2" );
  cout << "GOOD: value_to_yaml" << endl;


  cout << "- value_to_json" << endl;
  // NULL
  nlohmann::json null_json = value_to_json( null_val );
  assert( json_to_value( null_json ).is_null() && "JSON-NULL" );
  // BOOL
  assert( json_to_value( value_to_json( bool_val ) ).is_bool() && "JSON-BOOL" );
  assert( get<bool>( json_to_value( value_to_json( bool_val ) ).data ) == false && "JSON-BOOL2" );
  // INT
  assert( json_to_value( value_to_json( int_val ) ).is_int() && "JSON-INT" );
  assert( get<int64_t>( json_to_value( value_to_json( int_val ) ).data ) == 100 && "JSON-INT2" );
  // STRING
  assert( json_to_value( value_to_json( str_val ) ).is_string() && "JSON-STRING" );
  assert( get<string>( json_to_value( value_to_json( str_val ) ).data ) == "world" && "JSON-STRING2" );
  cout << "GOOD: value_to_json" << endl;
  return 0;
}