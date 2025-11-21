#pragma once

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

#include "constants.hpp"
#include "io.hpp"
#include "node.hpp"
#include "util.hpp"

using namespace std;

namespace kv
{
  namespace cli
  {
    inline Value* navigate( Value& root, const vector<node::Path>& components, bool create_parents = false, size_t depth = 0 );
    inline int exports_cmd( const string& fname, const string& format, bool pretty = false );
    inline int get_cmd( const string& fname, const string& path, const string& default_value, const string& default_type );
    inline int set_cmd( const string& fname, const string& path, const string& value, const string& type, bool is_create_parents, const string& from_format, const string& from_file, const string& split );
    inline int array_cmd( const string& fname, const string& array_cmd, const vector<string>& args );

    inline Value* navigate( Value& root, const vector<node::Path>& paths, bool is_create_parents, size_t deps )
    {
      if ( deps >= paths.size() )
      {
        return &root;
      }

      const node::Path& comp = paths[deps];

      if ( comp.type == constants::PATH_TYPE::KEY )
      {
        if ( !root.is_object() )
        {
          if ( !is_create_parents )
          {
            return nullptr;
          }

          root = Value( Value::Object{} );
        }

        auto& obj = get<Value::Object>( root.data );

        if ( is_create_parents && obj.find( comp.key ) == obj.end() && deps < paths.size() - 1 )
        {
          const auto& next = paths[deps + 1];

          if ( next.type == constants::PATH_TYPE::ARRAY || next.type == constants::PATH_TYPE::OBJECT )
          {
            obj[comp.key] = kv::Value( kv::Value::Array{} );
          }
          else
          {
            obj[comp.key] = kv::Value( kv::Value::Object{} );
          }
        }
        else if ( obj.find( comp.key ) == obj.end() )
        {
          if ( !is_create_parents )
          {
            return nullptr;
          }

          obj[comp.key] = kv::Value( nullptr );
        }

        return navigate( obj[comp.key], paths, is_create_parents, deps + 1 );
      }
      else if ( comp.type == constants::PATH_TYPE::ARRAY )
      {
        if ( !root.is_array() )
        {
          if ( !is_create_parents )
          {
            return nullptr;
          }

          root = kv::Value( kv::Value::Array{} );
        }

        vector<kv::Value>& arr = get<Value::Array>( root.data );
        int64_t idx = node::normalize_index( comp.index, arr.size() );

        if ( idx < 0 || idx >= static_cast<int64_t>( arr.size() ) )
        {
          if ( !is_create_parents )
          {
            return nullptr;
          }

          while ( static_cast<int64_t>( arr.size() ) <= idx )
          {
            arr.push_back( kv::Value( nullptr ) );
          }
        }

        return navigate( arr[idx], paths, is_create_parents, deps + 1 );
      }
      else if ( comp.type == constants::PATH_TYPE::OBJECT )
      {
        if ( !root.is_array() )
        {
          if ( !is_create_parents )
          {
            return nullptr;
          }

          root = kv::Value( kv::Value::Array{} );
        }

        auto& arr = get<kv::Value::Array>( root.data );
        arr.push_back( kv::Value( nullptr ) );
        return navigate( arr.back(), paths, is_create_parents, deps + 1 );
      }

      return nullptr;
    }

    // ------------------------
    //  █▀▀ █ █ █▀█ █▀█ █▀▄ ▀█▀
    //  █▀▀ ▄▀▄ █▀▀ █ █ █▀▄  █
    //  ▀▀▀ ▀ ▀ ▀   ▀▀▀ ▀ ▀  ▀
    // ------------------------
    //
    // bool pretty = false
    inline int exports_cmd( const string& filename, const string& format, bool pretty )
    {
      try
      {
        kv::Value root = io::open( filename );

        if ( format == "json" )
        {
          nlohmann::json json = io::value_to_json( root );

          if ( pretty )
          {
            cout << json.dump( 2 ) << endl;
          }
          else
          {
            cout << json.dump() << endl;
          }
        }
        else if ( format == "yaml" )
        {
          YAML::Node node = io::value_to_yaml( root );
          YAML::Emitter emitter;

          emitter << node;
          cout << emitter.c_str() << endl;
        }
        else
        {
          cerr << "[ERROR] FAILED TO EXPORT(UNKNOWN FORMAT): " << format << endl;
          return static_cast<int>( constants::EXIT_CODE::ARGUMENTS_ERR );
        }

        return 0;
      }
      catch ( const exception& e )
      {
        cerr << "[ERROR] " << e.what() << endl;
        return static_cast<int>( constants::EXIT_CODE::IO_ERR );
      }
    }

    // ---------------
    //  █▀▀ █▀▀ ▀█▀
    //  █ █ █▀▀  █
    //  ▀▀▀ ▀▀▀  ▀
    // ---------------
    inline int get_cmd( const string& filename, const string& path, const string& default_value, const string& default_type )
    {
      try
      {
        kv::Value root = io::open( filename );
        vector<node::Path> components = node::str_parse_to_paths( path );

        kv::Value* value = navigate( root, components );

        if ( !value || value->is_null() )
        {
          if ( !default_value.empty() )
          {
            kv::Value def = kv::Value::str_to_value( default_value, default_type );

            if ( def.is_string() )
            {
              cout << get<string>( def.data ) << endl;
            }
            else
            {
              cout << io::to_oneline_yaml( def ) << endl;
            }
            return 0;
          }

          return static_cast<int>( constants::EXIT_CODE::NODE_ERR );
        }

        if ( value->is_array() )
        {
          for ( const auto& item : get<kv::Value::Array>( value->data ) )
          {
            if ( item.is_string() )
            {
              cout << get<string>( item.data ) << endl;
            }
            else if ( item.is_object() || item.is_array() )
            {
              cout << io::to_oneline_yaml( item ) << endl;
            }
            else
            {
              cout << io::to_oneline_yaml( item ) << endl;
            }
          }
        }
        else if ( value->is_object() )
        {
          for ( const auto& [key, val] : get<kv::Value::Object>( value->data ) )
          {
            cout << util::str_escape_tab( key ) << "\t";

            if ( val.is_string() )
            {
              cout << get<string>( val.data );
            }
            else
            {
              cout << io::to_oneline_yaml( val );
            }

            cout << endl;
          }
        }
        else if ( value->is_string() )
        {
          cout << get<string>( value->data ) << endl;
        }
        else
        {
          cout << io::to_oneline_yaml( *value ) << endl;
        }

        return 0;
      }
      catch ( const exception& e )
      {
        cerr << "Error: " << e.what() << endl;
        return static_cast<int>( constants::EXIT_CODE::IO_ERR );
      }
    }

    // -------------
    //  █▀▀ █▀▀ ▀█▀
    //  ▀▀█ █▀▀  █
    //  ▀▀▀ ▀▀▀  ▀
    // -------------
    inline int set_cmd( const string& filename, const string& path, const string& value, const string& type, bool is_create_parents, const string& from_format, const string& from_file, const string& split )
    {
      try
      {
        kv::Value root = io::open( filename );
        vector<node::Path> paths = node::str_parse_to_paths( path );
        kv::Value* target = navigate( root, paths, is_create_parents );

        if ( !target )
        {
          cerr << "[ERROR] INVALID PATH" << endl;
          return static_cast<int>( constants::EXIT_CODE::NODE_ERR );
        }

        kv::Value new_value;

        if ( !from_format.empty() )
        {
          string content;
          if ( !from_file.empty() )
          {
            ifstream file( from_file );

            if ( !file )
            {
              cerr << "[ERROR] FAILED TO READ FILE: " << from_file << endl;
              return static_cast<int>( constants::EXIT_CODE::IO_ERR );
            }

            string line;
            while ( getline( file, line ) )
            {
              content += line + "\n";
            }
          }
          else
          {
            string line;
            while ( getline( cin, line ) )
            {
              content += line + "\n";
            }
          }

          if ( from_format == "json" )
          {
            nlohmann::json json = nlohmann::json::parse( content );
            new_value = io::json_to_value( json );
          }
          else if ( from_format == "yaml" )
          {
            YAML::Node node = YAML::Load( content );
            new_value = io::yaml_to_value( node );
          }
        }
        else if ( type == "object" && value.empty() )
        {
          new_value = kv::Value( kv::Value::Object{} );
        }
        else if ( type == "array" )
        {
          if ( value.empty() )
          {
            new_value = kv::Value( kv::Value::Array{} );
          }
          else if ( !split.empty() )
          {
            auto parts = util::str_split( value, split );
            kv::Value::Array arr;

            for ( const auto& part : parts )
            {
              arr.push_back( kv::Value::str_to_value( part ) );
            }

            new_value = kv::Value( arr );
          }
          else
          {
            kv::Value::Array arr;

            arr.push_back( kv::Value::str_to_value( value ) );
            new_value = kv::Value( arr );
          }
        }
        else if ( type == "null" )
        {
          new_value = kv::Value( nullptr );
        }
        else if ( !from_file.empty() && from_format.empty() )
        {
          ifstream file( from_file );

          if ( !file )
          {
            cerr << "[ERROR] FAILED TO READ FILE: " << from_file << endl;
            return static_cast<int>( constants::EXIT_CODE::IO_ERR );
          }

          stringstream buffer;
          buffer << file.rdbuf();
          string file_content = buffer.str();

          if ( !split.empty() && type == "array" )
          {
            auto parts = util::str_split( file_content, split );
            kv::Value::Array arr;

            for ( const auto& part : parts )
            {
              arr.push_back( kv::Value::str_to_value( part ) );
            }

            new_value = kv::Value( arr );
          }
          else
          {
            new_value = kv::Value::str_to_value( file_content, type );
          }
        }
        else
        {
          new_value = kv::Value::str_to_value( value, type );
        }

        *target = new_value;
        io::write( filename, root );

        return 0;
      }
      catch ( const exception& e )
      {
        cerr << "Error: " << e.what() << endl;
        return static_cast<int>( constants::EXIT_CODE::IO_ERR );
      }
    }

    // -------------------------
    //  █▀█ █▀▄ █▀▄ █▀▄ █▀█ █ █
    //  █▀█ █▀▄ █▀▄ █▀▄ █▀█  █
    //  ▀ ▀ ▀ ▀ ▀ ▀ ▀ ▀ ▀ ▀  ▀
    // -------------------------
    inline int array_cmd( const string& filename, const string& array_cmd, const vector<string>& args )
    {
      try
      {
        if ( args.empty() )
        {
          cerr << "[ERROR] REQUIRED MISSING" << endl;
          return static_cast<int>( constants::EXIT_CODE::ARGUMENTS_ERR );
        }

        string path_str = args[0];
        kv::Value root = io::open( filename );
        auto components = node::str_parse_to_paths( path_str );

        // ARRAY - GET
        // ===========
        //
        if ( array_cmd == "get" )
        {
          kv::Value* value = navigate( root, components );
          if ( !value || !value->is_array() )
          {
            cerr << "[ERROR] PATH IS NOT ARRAY" << endl;
            return static_cast<int>( constants::EXIT_CODE::NODE_ERR );
          }

          const vector<kv::Value>& arr = get<kv::Value::Array>( value->data );

          if ( args.size() <= 1 )
          {
            for ( const kv::Value& item : arr )
            {
              if ( item.is_string() )
              {
                cout << get<string>( item.data ) << endl;
              }
              else
              {
                cout << io::to_oneline_yaml( item ) << endl;
              }
            }
          }
          else
          {
            string range_str = args[1];
            if ( range_str.find( ".." ) != string::npos )
            {
              vector<string> parts = util::str_split( range_str, ".." );
              if ( parts.size() != 2 )
              {
                cerr << "[ERROR] BAD RANGE" << endl;
                return static_cast<int>( constants::EXIT_CODE::ARGUMENTS_ERR );
              }

              int64_t start = stoll( parts[0] );
              int64_t end = stoll( parts[1] );

              start = node::normalize_index( start, arr.size() );
              end = node::normalize_index( end, arr.size() );

              start = max( int64_t( 0 ), min( start, static_cast<int64_t>( arr.size() ) - 1 ) );
              end = max( int64_t( 0 ), min( end, static_cast<int64_t>( arr.size() ) - 1 ) );

              for ( int64_t i = start; i <= end; ++i )
              {
                const auto& item = arr[i];
                if ( item.is_string() )
                {
                  cout << get<string>( item.data ) << endl;
                }
                else
                {
                  cout << io::to_oneline_yaml( item ) << endl;
                }
              }
            }
            else
            {
              int64_t idx = stoll( range_str );
              idx = node::normalize_index( idx, arr.size() );

              if ( idx >= 0 && idx < static_cast<int64_t>( arr.size() ) )
              {
                const auto& item = arr[idx];
                if ( item.is_string() )
                {
                  cout << get<string>( item.data ) << endl;
                }
                else
                {
                  cout << io::to_oneline_yaml( item ) << endl;
                }
              }
            }
          }
          return 0;
        }
        // ARRAY - SET
        // ===========
        //
        else if ( array_cmd == "set" )
        {
          vector<string> values;
          string opt_type;
          bool opt_value = false;

          for ( size_t i = 1; i < args.size(); ++i )
          {
            if ( args[i] == "--values" )
            {
              opt_value = true;

              while ( ++i < args.size() && !util::str_starts_with( args[i], "--" ) )
              {
                values.push_back( args[i] );
              }

              --i;
            }
            else if ( args[i] == "--type" && i + 1 < args.size() )
            {
              opt_type = args[++i];
            }
            else if ( args[i] == "--value-string" )
            {
              while ( ++i < args.size() && !util::str_starts_with( args[i], "--" ) )
              {
                values.push_back( args[i] );

                if ( !opt_type.empty() )
                {
                  break;
                }
              }

              --i;
            }
            else if ( args[i] == "--value-number" )
            {
              while ( ++i < args.size() && !util::str_starts_with( args[i], "--" ) )
              {
                values.push_back( args[i] );

                if ( opt_type.empty() )
                {
                  opt_type = "number";
                }
              }

              --i;
            }
            else if ( args[i] == "--value-boolean" )
            {
              while ( ++i < args.size() && !util::str_starts_with( args[i], "--" ) )
              {
                values.push_back( args[i] );

                if ( opt_type.empty() )
                {
                  opt_type = "boolean";
                }
              }

              --i;
            }
            else if ( args[i] == "--value-null" )
            {
              values.push_back( "" );

              if ( opt_type.empty() )
              {
                opt_type = "null";
              }
            }
            else if ( !util::str_starts_with( args[i], "--" ) && !opt_value && values.empty() )
            {
              for ( size_t j = i; j < args.size() && !util::str_starts_with( args[j], "--" ); ++j )
              {
                values.push_back( args[j] );
              }

              break;
            }
          }

          kv::Value* target = navigate( root, components, true );
          kv::Value::Array new_array;

          for ( const auto& val : values )
          {
            if ( opt_type == "null" )
            {
              new_array.push_back( kv::Value( nullptr ) );
            }
            else
            {
              new_array.push_back( kv::Value::str_to_value( val, opt_type ) );
            }
          }

          *target = kv::Value( new_array );
          io::write( filename, root );
          return 0;
        }
        // ARRAY - PUSH
        // ===========
        //
        else if ( array_cmd == "push" )
        {
          vector<string> values;
          string type_hint;

          for ( size_t i = 1; i < args.size(); ++i )
          {
            if ( args[i] == "--type" && i + 1 < args.size() )
            {
              type_hint = args[++i];
            }
            else if ( args[i] == "--value-string" )
            {
              while ( ++i < args.size() && !util::str_starts_with( args[i], "--" ) )
              {
                values.push_back( args[i] );
              }
              --i;
            }
            else if ( args[i] == "--value-number" )
            {
              while ( ++i < args.size() && !util::str_starts_with( args[i], "--" ) )
              {
                values.push_back( args[i] );
                if ( type_hint.empty() )
                  type_hint = "number";
              }
              --i;
            }
            else if ( args[i] == "--value-boolean" )
            {
              while ( ++i < args.size() && !util::str_starts_with( args[i], "--" ) )
              {
                values.push_back( args[i] );
                if ( type_hint.empty() )
                  type_hint = "boolean";
              }
              --i;
            }
            else if ( args[i] == "--value-null" )
            {
              values.push_back( "" );
              if ( type_hint.empty() )
                type_hint = "null";
            }
            else if ( !util::str_starts_with( args[i], "--" ) )
            {
              values.push_back( args[i] );
            }
          }

          kv::Value* target = navigate( root, components, true );
          if ( !target->is_array() )
          {
            *target = kv::Value( kv::Value::Array{} );
          }

          auto& arr = get<kv::Value::Array>( target->data );
          for ( const auto& val : values )
          {
            if ( type_hint == "null" )
            {
              arr.push_back( kv::Value( nullptr ) );
            }
            else
            {
              arr.push_back( kv::Value::str_to_value( val, type_hint ) );
            }
          }

          io::write( filename, root );
          return 0;
        }
        // ARRAY - SHIFT
        // =============
        //
        else if ( array_cmd == "shift" )
        {
          if ( args.size() < 2 )
          {
            cerr << "Error: Shift count required" << endl;
            return static_cast<int>( constants::EXIT_CODE::ARGUMENTS_ERR );
          }

          int n = stoi( args[1] );
          kv::Value* target = navigate( root, components );

          if ( !target || !target->is_array() )
          {
            cerr << "Error: Path does not point to an array" << endl;
            return static_cast<int>( constants::EXIT_CODE::NODE_ERR );
          }

          auto& arr = get<kv::Value::Array>( target->data );
          if ( !arr.empty() && n != 0 )
          {
            n = n % static_cast<int>( arr.size() );
            if ( n != 0 )
            {
              if ( n > 0 )
              {
                rotate( arr.begin(), arr.begin() + n, arr.end() );
              }
              else
              {
                rotate( arr.begin(), arr.end() + n, arr.end() );
              }
            }
          }

          io::write( filename, root );
          return 0;
        }
        // ARRAY - REMOVE
        // ==============
        //
        else if ( array_cmd == "remove" )
        {
          if ( args.size() < 2 )
          {
            cerr << "[ERROR] <index | <from_index> <to_index>> REQUIRED" << endl;
            return static_cast<int>( constants::EXIT_CODE::ARGUMENTS_ERR );
          }

          kv::Value* target = navigate( root, components );
          if ( !target || !target->is_array() )
          {
            cerr << "[ERROR] PATH IS NOT ARRAY" << endl;
            return static_cast<int>( constants::EXIT_CODE::NODE_ERR );
          }

          vector<kv::Value>& arr = get<kv::Value::Array>( target->data );
          string range_str = args[1];

          if ( range_str.find( ".." ) != string::npos )
          {
            auto parts = util::str_split( range_str, ".." );
            if ( parts.size() != 2 )
            {
              cerr << "[ERROR] INVALID RANGE" << endl;
              return static_cast<int>( constants::EXIT_CODE::ARGUMENTS_ERR );
            }

            int64_t start = stoll( parts[0] );
            int64_t end = stoll( parts[1] );

            start = node::normalize_index( start, arr.size() );
            end = node::normalize_index( end, arr.size() );

            start = max( int64_t( 0 ), min( start, static_cast<int64_t>( arr.size() ) - 1 ) );
            end = max( int64_t( 0 ), min( end, static_cast<int64_t>( arr.size() ) - 1 ) );

            if ( start <= end )
            {
              arr.erase( arr.begin() + start, arr.begin() + end + 1 );
            }
          }
          else
          {
            int64_t idx = stoll( range_str );
            idx = node::normalize_index( idx, arr.size() );

            if ( idx >= 0 && idx < static_cast<int64_t>( arr.size() ) )
            {
              arr.erase( arr.begin() + idx );
            }
          }

          io::write( filename, root );
          return 0;
        }
        else if ( array_cmd == "length" )
        {
          kv::Value* target = navigate( root, components );
          if ( !target || !target->is_array() )
          {
            cerr << "[ERROR] PATH IS NOT ARRAY" << endl;
            return static_cast<int>( constants::EXIT_CODE::NODE_ERR );
          }

          cout << get<kv::Value::Array>( target->data ).size() << endl;
          return 0;
        }
        else if ( array_cmd == "type" )
        {
          if ( args.size() < 2 )
          {
            cerr << "[ERROR] <index> REQUIRED" << endl;
            return static_cast<int>( constants::EXIT_CODE::ARGUMENTS_ERR );
          }

          kv::Value* target = navigate( root, components );
          if ( !target || !target->is_array() )
          {
            cerr << "[ERROR] PATH IS NOT ARRAY" << endl;
            return static_cast<int>( constants::EXIT_CODE::NODE_ERR );
          }

          const auto& arr = get<kv::Value::Array>( target->data );
          int64_t index = stoll( args[1] );
          index = node::normalize_index( index, arr.size() );

          if ( index < 0 || index >= static_cast<int64_t>( arr.size() ) )
          {
            cout << "undefined" << endl;
          }
          else
          {
            cout << arr[index].type_name_str() << endl;
          }

          return 0;
        }

        cerr << "[ERROR] BAD ARRAY COMMAND: " << array_cmd << endl;
        return static_cast<int>( constants::EXIT_CODE::ARGUMENTS_ERR );
      }
      catch ( const exception& e )
      {
        cerr << "[ERROR] " << e.what() << endl;
        return static_cast<int>( constants::EXIT_CODE::IO_ERR );
      }
    }

  } // namespace cli
} // namespace kv