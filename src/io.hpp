#pragma once

#include <fstream>
#include <iostream>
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
    inline kv::Value yaml_to_value( const YAML::Node& node );
    inline YAML::Node value_to_yaml( const kv::Value& value );
    inline kv::Value json_to_value( const nlohmann::json& j );
    inline nlohmann::json value_to_json( const kv::Value& value );

    inline constants::DOC_TYPE check_filename_ext( const string& filename )
    {
      if ( util::str_ends_with( filename, ".yaml" ) || util::str_ends_with( filename, ".yml" ) )
      {
        return constants::YAML;
      }
      else if ( util::str_ends_with( filename, ".json" ) )
      {
        return constants::JSON;
      }

      return constants::UNKNOWN;
    }

    inline constants::DOC_TYPE detect_doc_type( const string& content )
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

    /**
     * YAML -> Value
     * =============
     *
     */
    inline kv::Value yaml_to_value( const YAML::Node& yaml )
    {
      if ( !yaml.IsDefined() || yaml.IsNull() )
      {
        return kv::Value( nullptr );
      }
      else if ( yaml.IsScalar() )
      {
        string str = yaml.as<string>();

        if ( yaml.Tag() == "tag:yaml.org,2002:bool" || util::str_to_lower( str ) == "true" || util::str_to_lower( str ) == "false" )
        {
          try
          {
            return kv::Value( yaml.as<bool>() );
          }
          catch ( ... )
          {}
        }

        if ( yaml.Tag() != "tag:yaml.org,2002:str" )
        {
          try
          {
            int64_t val = yaml.as<int64_t>();
            return kv::Value( val );
          }
          catch ( ... )
          {}

          try
          {
            return kv::Value( yaml.as<double>() );
          }
          catch ( ... )
          {}
        }

        return kv::Value( str );
      }
      else if ( yaml.IsSequence() )
      {
        kv::Value::Array arr;

        for ( const auto& item : yaml )
        {
          arr.push_back( yaml_to_value( item ) );
        }

        return kv::Value( arr );
      }
      else if ( yaml.IsMap() )
      {
        kv::Value::Object obj;

        for ( const auto& pair : yaml )
        {
          string key = pair.first.as<string>();
          obj[key] = yaml_to_value( pair.second );
        }

        return kv::Value( obj );
      }

      return kv::Value( nullptr );
    }

    /**
     * Value -> YAML
     * =============
     *
     */
    inline YAML::Node value_to_yaml( const kv::Value& v )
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

        for ( const auto& item : get<kv::Value::Array>( v.data ) )
        {
          node.push_back( value_to_yaml( item ) );
        }

        return node;
      }
      else if ( v.is_object() )
      {
        YAML::Node node;

        for ( const auto& [key, val] : get<kv::Value::Object>( v.data ) )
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
    inline kv::Value json_to_value( const nlohmann::json& json )
    {
      if ( json.is_boolean() )
      {
        return kv::Value( json.get<bool>() );
      }
      else if ( json.is_number_integer() )
      {
        return kv::Value( json.get<int64_t>() );
      }
      else if ( json.is_number_float() )
      {
        return kv::Value( json.get<double>() );
      }
      else if ( json.is_string() )
      {
        return kv::Value( json.get<string>() );
      }
      else if ( json.is_array() )
      {
        kv::Value::Array arr;

        for ( const auto& item : json )
        {
          arr.push_back( json_to_value( item ) );
        }

        return kv::Value( arr );
      }
      else if ( json.is_object() )
      {
        kv::Value::Object obj;
        for ( const auto& [key, val] : json.items() )
        {
          obj[key] = json_to_value( val );
        }
        return kv::Value( obj );
      }
      else if ( json.is_null() )
      {
        return kv::Value( nullptr );
      }

      return kv::Value( nullptr );
    }

    /**
     * JSON -> Value
     * =============
     *
     */
    inline nlohmann::json value_to_json( const kv::Value& v )
    {

      if ( v.is_bool() )
      {
        return nlohmann::json( get<bool>( v.data ) );
      }
      else if ( v.is_float() )
      {
        return nlohmann::json( get<double>( v.data ) );
      }
      else if ( v.is_int() )
      {
        return nlohmann::json( get<int64_t>( v.data ) );
      }
      else if ( v.is_string() )
      {
        return nlohmann::json( get<string>( v.data ) );
      }
      else if ( v.is_array() )
      {
        nlohmann::json j = nlohmann::json::array();

        for ( const auto& item : get<kv::Value::Array>( v.data ) )
        {
          j.push_back( value_to_json( item ) );
        }

        return j;
      }
      else if ( v.is_object() )
      {
        nlohmann::json j = nlohmann::json::object();
        for ( const auto& [key, val] : get<kv::Value::Object>( v.data ) )
        {
          j[key] = value_to_json( val );
        }
        return j;
      }
      else if ( v.is_null() )
      {
        return nlohmann::json( nullptr );
      }

      return nlohmann::json();
    }

    inline kv::Value open( const string& filename )
    {
      const constants::DOC_TYPE type = check_filename_ext( filename );

      if ( type == constants::UNKNOWN )
      {
        return kv::Value( kv::Value::Object{} );
      }
      if ( type == constants::YAML )
      {
        YAML::Node node = YAML::LoadFile( filename );
        return yaml_to_value( node );
      }
      else if ( type == constants::JSON )
      {
        ifstream file( filename );

        if ( !file )
        {
          throw runtime_error( "I/O: FAILED TO OPEN - " + filename );
        }

        nlohmann::json j;
        file >> j;

        return json_to_value( j );
      }

      throw runtime_error( "I/O: FAILED TO OPEN(UNKNOWN FILE) - " + filename );
    }

    inline void write( const string& filename, const kv::Value& value )
    {
      const constants::DOC_TYPE type = check_filename_ext( filename );

      if ( type == constants::YAML )
      {
        YAML::Node node = value_to_yaml( value );
        YAML::Emitter emitter;

        emitter << node;
        ofstream file( filename );

        if ( !file )
        {
          throw runtime_error( "I/O: FAILED TO WRITE YAML - " + filename );
        }

        file << emitter.c_str();
      }
      else if ( type == constants::JSON )
      {
        nlohmann::json j = value_to_json( value );
        ofstream file( filename );

        if ( !file )
        {
          throw runtime_error( "I/O: FAILED TO WRITE JSON - " + filename );
        }

        file << j.dump( 2 );
      }
      else
      {
        throw runtime_error( "I/O: FAILED TO WRITE(UNKNOWN FORMAT) - " + filename );
      }
    }

    inline void write_raw( const string& filename, const string& content )
    {
      ofstream file( filename );

      if ( !file )
      {
        throw runtime_error( "I/O: FAILED TO WRITE(RAW) - " + filename );
      }

      file << content;
    }

    inline string to_oneline_yaml( const kv::Value& value )
    {
      if ( value.is_bool() )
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
        const vector<kv::Value>& arr = get<kv::Value::Array>( value.data );

        for ( size_t i = 0; i < arr.size(); ++i )
        {
          if ( i > 0 )
          {
            result += ", ";
          }

          if ( arr[i].is_string() )
          {
            result += "\"" + get<string>( arr[i].data ) + "\"";
          }
          else
          {
            result += to_oneline_yaml( arr[i] );
          }
        }

        result += "]";

        return result;
      }
      else if ( value.is_object() )
      {
        string result = "{";
        const auto& obj = get<kv::Value::Object>( value.data );
        bool first = true;

        for ( const auto& [k, v] : obj )
        {
          if ( !first )
          {
            result += ", ";
          }

          first = false;
          result += k + ": ";

          if ( v.is_string() )
          {
            result += "\"" + get<string>( v.data ) + "\"";
          }
          else
          {
            result += to_oneline_yaml( v );
          }
        }

        result += "}";

        return result;
      }
      else if ( value.is_null() )
      {
        return "null";
      }

      return "";
    }

    inline int read_stdin( const string& dest )
    {
      string content, line;
      while ( getline( cin, line ) )
      {
        content += line + "\n";
      }

      string filename;
      constants::DOC_TYPE type = io::detect_doc_type( content );

      if ( !dest.empty() )
      {
        filename = dest;
      }
      else
      {
        if ( type == constants::JSON )
        {
          filename = util::generate_tmp_filename( "json" );
        }
        else if ( type == constants::YAML )
        {
          filename = util::generate_tmp_filename( "yaml" );
        }
        else
        {
          filename = util::generate_tmp_filename( "txt" );
        }
      }

      try
      {
        write_raw( filename, content );

        if ( dest.empty() )
        {
          cout << filename << endl;
        }
      }
      catch ( const exception& e )
      {
        cerr << "[ERROR] I/O FAILED TO WRITE FILE (STDIN) - " << e.what() << endl;
        return static_cast<int>( constants::EXIT_CODE::IO_ERR );
      }

      return 0;
    }
  } // namespace io
} // namespace kv
