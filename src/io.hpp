#pragma once

#include <string>

#include <nlohmann/json.hpp>
#include <yaml-cpp/yaml.h>

#include "core.hpp"
#include "util.hpp"

using namespace std;

namespace kv
{
  namespace io
  {
    // YAML -> Value
    inline Value yaml_to_value( const YAML::Node& node );
    // Value -> YAML
    inline YAML::Node value_to_yaml( const Value& value );
    // JSON -> Value
    inline Value json_to_value( const nlohmann::json& j );
    // Value -> JSON
    inline nlohmann::json value_to_json( const Value& value );

    inline bool check_yaml_ext( const string& filename )
    {
      return util::str_ends_with( filename, ".yaml" ) || util::str_ends_with( filename, ".yml" );
    }

    inline bool check_json_ext( const string& filename )
    {
      return util::str_ends_with( filename, ".json" );
    }

    // YAML -> Value
    inline Value yaml_to_value( const YAML::Node& node )
    {
      if ( !node.IsDefined() || node.IsNull() )
      {
        return Value( nullptr );
      }
      if ( node.IsScalar() )
      {
        string str = node.as<string>();

        if ( node.Tag() == "tag:yaml.org,2002:bool" || util::str_to_lower( str ) == "true" || util::str_to_lower( str ) == "false" )
        {
          try
          {
            return Value( node.as<bool>() );
          }
          catch ( ... )
          {}
        }

        if ( node.Tag() != "tag:yaml.org,2002:str" )
        {
          try
          {
            int64_t val = node.as<int64_t>();
            return Value( val );
          }
          catch ( ... )
          {}

          try
          {
            return Value( node.as<double>() );
          }
          catch ( ... )
          {}
        }

        return Value( str );
      }
      if ( node.IsSequence() )
      {
        Value::Array arr;
        for ( const auto& item : node )
        {
          arr.push_back( yaml_to_value( item ) );
        }
        return Value( arr );
      }
      if ( node.IsMap() )
      {
        Value::Object obj;
        for ( const auto& pair : node )
        {
          string key = pair.first.as<string>();
          obj[key] = yaml_to_value( pair.second );
        }
        return Value( obj );
      }
      return Value( nullptr );
    }

    // Value -> YAML
    inline YAML::Node value_to_yaml( const Value& value )
    {
      if ( value.is_null() )
      {
        return YAML::Node( YAML::NodeType::Null );
      }
      if ( value.is_bool() )
      {
        return YAML::Node( get<bool>( value.data ) );
      }
      if ( value.is_int() )
      {
        return YAML::Node( get<int64_t>( value.data ) );
      }
      if ( value.is_float() )
      {
        return YAML::Node( get<double>( value.data ) );
      }
      if ( value.is_string() )
      {
        return YAML::Node( get<string>( value.data ) );
      }
      if ( value.is_array() )
      {
        YAML::Node node;
        for ( const auto& item : get<Value::Array>( value.data ) )
        {
          node.push_back( value_to_yaml( item ) );
        }
        return node;
      }
      if ( value.is_object() )
      {
        YAML::Node node;
        for ( const auto& [key, val] : get<Value::Object>( value.data ) )
        {
          node[key] = value_to_yaml( val );
        }
        return node;
      }
      return YAML::Node();
    }

    // JSON을 Value로 변환
    inline Value json_to_value( const nlohmann::json& j )
    {
      if ( j.is_null() )
      {
        return Value( nullptr );
      }
      if ( j.is_boolean() )
      {
        return Value( j.get<bool>() );
      }
      if ( j.is_number_integer() )
      {
        return Value( j.get<int64_t>() );
      }
      if ( j.is_number_float() )
      {
        return Value( j.get<double>() );
      }
      if ( j.is_string() )
      {
        return Value( j.get<string>() );
      }
      if ( j.is_array() )
      {
        Value::Array arr;
        for ( const auto& item : j )
        {
          arr.push_back( json_to_value( item ) );
        }
        return Value( arr );
      }
      if ( j.is_object() )
      {
        Value::Object obj;
        for ( auto& [key, val] : j.items() )
        {
          obj[key] = json_to_value( val );
        }
        return Value( obj );
      }
      return Value( nullptr );
    }

    // JSON -> Value
    inline nlohmann::json value_to_json( const Value& value )
    {
      if ( value.is_null() )
      {
        return nlohmann::json( nullptr );
      }
      if ( value.is_bool() )
      {
        return nlohmann::json( get<bool>( value.data ) );
      }
      if ( value.is_int() )
      {
        return nlohmann::json( get<int64_t>( value.data ) );
      }
      if ( value.is_float() )
      {
        return nlohmann::json( get<double>( value.data ) );
      }
      if ( value.is_string() )
      {
        return nlohmann::json( get<string>( value.data ) );
      }
      if ( value.is_array() )
      {
        nlohmann::json j = nlohmann::json::array();
        for ( const auto& item : get<Value::Array>( value.data ) )
        {
          j.push_back( value_to_json( item ) );
        }
        return j;
      }
      if ( value.is_object() )
      {
        nlohmann::json j = nlohmann::json::object();
        for ( const auto& [key, val] : get<Value::Object>( value.data ) )
        {
          j[key] = value_to_json( val );
        }
        return j;
      }
      return nlohmann::json();
    }
  } // namespace io
} // namespace kv
