#pragma once

#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>
#include <yaml-cpp/yaml.h>

#include "constants.hpp"
#include "core.hpp"
#include "util.hpp"

using namespace std;

namespace kv
{
  namespace io
  {
    /**
     * YAML
     * ====
     *
     */
    // YAML -> Value
    inline Value yaml_to_value( const YAML::Node& node );
    // Value -> YAML
    inline YAML::Node value_to_yaml( const Value& value );

    /**
     * JSON
     * ====
     *
     */
    // JSON -> Value
    inline Value json_to_value( const nlohmann::json& j );
    // Value -> JSON
    inline nlohmann::json value_to_json( const Value& value );

    /**
     * UTILS
     * =====
     */
    inline constants::DOC_TYPE detect_format( const string& content )
    {
      string trimmed = util::str_trim( content );
      if ( trimmed.empty() )
      {
        return constants::DOC_TYPE::UNKNOWN;
      }

      try
      {
        auto j = nlohmann::json::parse( trimmed );
        return constants::DOC_TYPE::JSON;
      }
      catch ( ... )
      {}

      try
      {
        YAML::Load( trimmed );
        return constants::DOC_TYPE::YAML;
      }
      catch ( ... )
      {}

      return constants::DOC_TYPE::UNKNOWN;
    }


    inline bool check_yaml_ext( const string& filename )
    {
      return util::str_ends_with( filename, ".yaml" ) || util::str_ends_with( filename, ".yml" );
    }

    inline bool check_json_ext( const string& filename )
    {
      return util::str_ends_with( filename, ".json" );
    }

    /**
     * YAML -> Value
     * =============
     *
     */
    inline Value yaml_to_value( const YAML::Node& yaml )
    {
      if ( !yaml.IsDefined() || yaml.IsNull() )
      {
        return Value( nullptr );
      }
      else if ( yaml.IsScalar() )
      {
        string str = yaml.as<string>();

        if ( yaml.Tag() == "tag:yaml.org,2002:bool" || util::str_to_lower( str ) == "true" || util::str_to_lower( str ) == "false" )
        {
          try
          {
            return Value( yaml.as<bool>() );
          }
          catch ( ... )
          {}
        }

        if ( yaml.Tag() != "tag:yaml.org,2002:str" )
        {
          try
          {
            int64_t val = yaml.as<int64_t>();
            return Value( val );
          }
          catch ( ... )
          {}

          try
          {
            return Value( yaml.as<double>() );
          }
          catch ( ... )
          {}
        }

        return Value( str );
      }
      else if ( yaml.IsSequence() )
      {
        Value::Array arr;

        for ( const auto& item : yaml )
        {
          arr.push_back( yaml_to_value( item ) );
        }

        return Value( arr );
      }
      else if ( yaml.IsMap() )
      {
        Value::Object obj;

        for ( const auto& pair : yaml )
        {
          string key = pair.first.as<string>();
          obj[key] = yaml_to_value( pair.second );
        }

        return Value( obj );
      }

      return Value( nullptr );
    }

    /**
     * Value -> YAML
     * =============
     *
     */
    inline YAML::Node value_to_yaml( const Value& v )
    {
      if ( v.is_null() )
      {
        return YAML::Node( YAML::NodeType::Null );
      }
      else if ( v.is_bool() )
      {
        return YAML::Node( get<bool>( v.data ) );
      }
      else if ( v.is_int() )
      {
        return YAML::Node( get<int64_t>( v.data ) );
      }
      else if ( v.is_float() )
      {
        return YAML::Node( get<double>( v.data ) );
      }
      else if ( v.is_string() )
      {
        return YAML::Node( get<string>( v.data ) );
      }
      else if ( v.is_array() )
      {
        YAML::Node node;

        for ( const auto& item : get<Value::Array>( v.data ) )
        {
          node.push_back( value_to_yaml( item ) );
        }

        return node;
      }
      else if ( v.is_object() )
      {
        YAML::Node node;

        for ( const auto& [key, val] : get<Value::Object>( v.data ) )
        {
          node[key] = value_to_yaml( val );
        }

        return node;
      }

      return YAML::Node();
    }

    /**
     * JSON -> Value
     * =============
     *
     */
    inline Value json_to_value( const nlohmann::json& json )
    {
      if ( json.is_null() )
      {
        return Value( nullptr );
      }
      else if ( json.is_boolean() )
      {
        return Value( json.get<bool>() );
      }
      else if ( json.is_number_integer() )
      {
        return Value( json.get<int64_t>() );
      }
      else if ( json.is_number_float() )
      {
        return Value( json.get<double>() );
      }
      else if ( json.is_string() )
      {
        return Value( json.get<string>() );
      }
      else if ( json.is_array() )
      {
        Value::Array arr;

        for ( const auto& item : json )
        {
          arr.push_back( json_to_value( item ) );
        }

        return Value( arr );
      }
      else if ( json.is_object() )
      {
        Value::Object obj;
        return Value( obj );
      }

      return Value( nullptr );
    }

    /**
     * JSON -> Value
     * =============
     *
     */
    inline nlohmann::json value_to_json( const Value& v )
    {
      if ( v.is_null() )
      {
        return nlohmann::json( nullptr );
      }
      else if ( v.is_bool() )
      {
        return nlohmann::json( get<bool>( v.data ) );
      }
      else if ( v.is_int() )
      {
        return nlohmann::json( get<int64_t>( v.data ) );
      }
      else if ( v.is_float() )
      {
        return nlohmann::json( get<double>( v.data ) );
      }
      else if ( v.is_string() )
      {
        return nlohmann::json( get<string>( v.data ) );
      }
      else if ( v.is_array() )
      {
        nlohmann::json j = nlohmann::json::array();

        for ( const auto& item : get<Value::Array>( v.data ) )
        {
          j.push_back( value_to_json( item ) );
        }

        return j;
      }

      if ( v.is_object() )
      {
        nlohmann::json j = nlohmann::json::object();
        return j;
      }

      return nlohmann::json();
    }

    inline Value open( const string& filename )
    {
      if ( !filesystem::exists( filename ) )
      {
        return Value( Value::Object{} );
      }
      else if ( check_yaml_ext( filename ) )
      {
        YAML::Node node = YAML::LoadFile( filename );
        return yaml_to_value( node );
      }
      else if ( check_json_ext( filename ) )
      {
        ifstream file( filename );

        if ( !file )
        {
          throw runtime_error( "FAILED TO LOAD: " + filename );
        }

        nlohmann::json j;
        file >> j;

        return json_to_value( j );
      }

      throw runtime_error( "FAILED TO LOAD UNKNOWN FORMAT: " + filename );
    }

    inline void write( const string& filename, const Value& value )
    {
      if ( check_yaml_ext( filename ) )
      {
        YAML::Node node = value_to_yaml( value );

        YAML::Emitter emitter;
        emitter << node;

        ofstream file( filename );
        if ( !file )
        {
          throw runtime_error( "FAILE TO WRITE: " + filename );
        }

        file << emitter.c_str();
      }
      else if ( check_json_ext( filename ) )
      {
        nlohmann::json j = value_to_json( value );
        ofstream file( filename );

        if ( !file )
        {
          throw runtime_error( "FAILE TO WRITE: " + filename );
        }

        file << j.dump( 2 );
      }
      else
      {
        throw runtime_error( "FAILE TO UNKNOEN WRITE: " + filename );
      }
    }

    inline void write_raw( const string& filename, const string& content )
    {
      ofstream file( filename );

      if ( !file )
      {
        throw runtime_error( "FAILE TO WRITE: " + filename );
      }

      file << content;
    }


    inline string write_stdout( const Value& value )
    {
      if ( value.is_null() )
      {
        return "null";
      }
      else if ( value.is_bool() )
      {
        return get<bool>( value.data ) ? "true" : "false";
      }
      else if ( value.is_int() )
      {
        return to_string( get<int64_t>( value.data ) );
      }
      else if ( value.is_float() )
      {
        ostringstream oss;
        oss << get<double>( value.data );

        return oss.str();
      }
      else if ( value.is_string() )
      {
        return get<string>( value.data );
      }
      else if ( value.is_array() )
      {
        string result = "[";
        const auto& arr = get<Value::Array>( value.data );

        for ( size_t i = 0; i < arr.size(); ++i )
        {
          if ( i > 0 )
          {
            result += " , ";
          }

          if ( arr[i].is_string() )
          {
            result += "\"" + get<string>( arr[i].data ) + "\"";
          }
          else
          {
            result += write_stdout( arr[i] );
          }
        }

        result += "]";

        return result;
      }
      else if ( value.is_object() )
      {
        string result = "{";
        const auto& obj = get<Value::Object>( value.data );
        bool first = true;

        for ( const auto& [key, val] : obj )
        {
          if ( !first )
          {
            result += ", ";
          }

          first = false;
          result += key + ": ";

          if ( val.is_string() )
          {
            result += "\"" + get<string>( val.data ) + "\"";
          }
          else
          {
            result += write_stdout( val );
          }
        }

        result += "}";

        return result;
      }

      return "";
    }
  } // namespace io
} // namespace kv
