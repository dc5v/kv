#pragma once

#include <filesystem>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "cli.hpp"
#include "constants.hpp"
#include "core.hpp"
#include "io.hpp"
#include "node.hpp"
#include "util.hpp"

using namespace std;

namespace kv
{
  inline int kv_main( int argc, char* argv[] )
  {
    vector<string> args;

    for ( int i = 1; i < argc; ++i )
    {
      string arg = util::str_trim( argv[i] );
      args.push_back( arg );
    }

    //  █ █ █▀▀ █   █▀█
    //  █▀█ █▀▀ █   █▀▀
    //  ▀ ▀ ▀▀▀ ▀▀▀ ▀
    //  ---------------
    //
    if ( args.size() == 1 && ( args[0] == "--help" || args[0] == "-h" ) )
    {
      cout << constants::HELP << endl;
      return static_cast<int>( kv::constants::EXIT_CODE::SUCCESS );
    }

    if ( util::is_stdin() )
    {
      if ( args.empty() || ( args.size() == 1 && !filesystem::exists( args[0] ) ) )
      {
        string dest = args.empty() ? "" : args[0];
        return io::read_stdin( dest );
      }
    }

    if ( args.empty() || args.size() < 3 )
    {
      cerr << "[ERROR] REQUIRED ARGUMENTS MISSING" << endl;
      return static_cast<int>( kv::constants::EXIT_CODE::ARGUMENTS_ERR );
    }

    string filename = util::str_trim( args[0] );
    string command = util::str_to_lower( util::str_trim( args[1] ) );

    //  █▀▀ █ █ █▀█ █▀█ █▀▄ ▀█▀
    //  █▀▀ ▄▀▄ █▀▀ █ █ █▀▄  █
    //  ▀▀▀ ▀ ▀ ▀   ▀▀▀ ▀ ▀  ▀
    //  -----------------------
    //
    if ( command == "export" )
    {
      string format = args[2];
      bool opt_pretty = false;

      for ( size_t i = 3; i < args.size(); ++i )
      {
        if ( args[i] == "--pretty" )
        {
          opt_pretty = true;
        }
      }

      return cli::exports_cmd( filename, format, opt_pretty );
    }


    //  █▀▀ █▀▀ ▀█▀
    //  █ █ █▀▀  █
    //  ▀▀▀ ▀▀▀  ▀
    //  ------------
    //
    string path = args[2];
    if ( command == "get" )
    {
      string opt_default_value;
      string opt_default_type = "string";

      for ( size_t i = 3; i < args.size(); ++i )
      {
        if ( args[i] == "--default-value" && i + 1 < args.size() )
        {
          opt_default_value = args[++i];
        }
        else if ( args[i] == "--default-type" && i + 1 < args.size() )
        {
          opt_default_type = args[++i];
        }
      }

      return cli::get_cmd( filename, path, opt_default_value, opt_default_type );
    }

    //  █▀▀ █▀▀ ▀█▀
    //  ▀▀█ █▀▀  █
    //  ▀▀▀ ▀▀▀  ▀
    //  ------------
    //
    else if ( command == "set" )
    {
      string opt_value;
      string opt_type;
      bool opt_parents = false;
      string opt_from_format;
      string opt_from_file;
      string opt_split;

      if ( args.size() > 3 && !util::str_starts_with( args[3], "--" ) )
      {
        opt_value = args[3];
      }

      for ( size_t i = 3; i < args.size(); ++i )
      {
        if ( args[i] == "--type" && i + 1 < args.size() )
        {
          opt_type = args[++i];
        }
        else if ( args[i] == "-p" || args[i] == "--parents" )
        {
          opt_parents = true;
        }
        else if ( args[i] == "--from-json" )
        {
          opt_from_format = "json";
        }
        else if ( args[i] == "--from-yaml" )
        {
          opt_from_format = "yaml";
        }
        else if ( args[i] == "--from-file" && i + 1 < args.size() )
        {
          opt_from_file = args[++i];
        }
        else if ( args[i] == "--split" && i + 1 < args.size() )
        {
          opt_split = args[++i];
        }
      }

      return cli::set_cmd( filename, path, opt_value, opt_type, opt_parents, opt_from_format, opt_from_file, opt_split );
    }

    //  ▀█▀ █ █ █▀█ █▀▀
    //   █   █  █▀▀ █▀▀
    //   ▀   ▀  ▀   ▀▀▀
    //  ---------------
    //
    else if ( command == "type" )
    {
      try
      {
        kv::Value root = io::open( filename );
        auto components = node::str_parse_to_paths( path );
        kv::Value* value = cli::navigate( root, components );

        if ( !value )
        {
          cout << "undefined" << endl;
        }
        else
        {
          cout << value->type_name_str() << endl;
        }
        return 0;
      }
      catch ( const exception& e )
      {
        cerr << "[ERROR] " << e.what() << endl;
        return static_cast<int>( kv::constants::EXIT_CODE::IO_ERR );
      }
    }

    //  █▀▀ █▄█ █▀█ ▀█▀ █ █
    //  █▀▀ █ █ █▀▀  █   █
    //  ▀▀▀ ▀ ▀ ▀    ▀   ▀
    //  -------------------
    //
    else if ( command == "empty" )
    {
      try
      {
        kv::Value root = io::open( filename );
        auto components = node::str_parse_to_paths( path );
        kv::Value* value = cli::navigate( root, components );

        if ( !value || value->is_null() )
        {
          return 0;
        }

        if ( value->is_string() )
        {
          return get<string>( value->data ).empty() ? 0 : 1;
        }

        if ( value->is_array() )
        {
          return get<kv::Value::Array>( value->data ).empty() ? 0 : 1;
        }

        if ( value->is_object() )
        {
          return get<kv::Value::Object>( value->data ).empty() ? 0 : 1;
        }

        return 1;
      }
      catch ( const exception& e )
      {
        cerr << "[ERROR] " << e.what() << endl;
        return static_cast<int>( kv::constants::EXIT_CODE::IO_ERR );
      }
    }

    //  █ █ █▀▀ █ █ █▀▀
    //  █▀▄ █▀▀  █  ▀▀█
    //  ▀ ▀ ▀▀▀  ▀  ▀▀▀
    //  ---------------
    //
    else if ( command == "keys" )
    {
      try
      {
        kv::Value root = io::open( filename );
        vector<node::Path> components = node::str_parse_to_paths( path );
        kv::Value* value = cli::navigate( root, components );

        if ( !value || !value->is_object() )
        {
          cerr << "[ERROR] PATH IS NOT OBJECT" << endl;
          return static_cast<int>( kv::constants::EXIT_CODE::NODE_ERR );
        }

        for ( const auto& [k, v] : get<kv::Value::Object>( value->data ) )
        {
          cout << k << endl;
        }

        return 0;
      }
      catch ( const exception& e )
      {
        cerr << "[ERROR] " << e.what() << endl;
        return static_cast<int>( kv::constants::EXIT_CODE::IO_ERR );
      }
    }

    //  █▀▄ █▀▀ █▄ ▄█ █▀█ █ █ █▀▀
    //  █▀▄ █▀▀ █ ▀ █ █ █ █ █ █▀▀
    //  ▀ ▀ ▀▀▀ ▀   ▀ ▀▀▀  ▀  ▀▀▀
    //  -------------------------
    //
    else if ( command == "remove" )
    {
      try
      {
        kv::Value root = io::open( filename );
        auto components = node::str_parse_to_paths( path );

        if ( components.empty() )
        {
          cerr << "[ERROR] CANNOT REMOVE ROOT" << endl;
          return static_cast<int>( kv::constants::EXIT_CODE::NODE_ERR );
        }

        vector<node::Path> parent_path( components.begin(), components.end() - 1 );
        kv::Value* parent = parent_path.empty() ? &root : cli::navigate( root, parent_path );

        if ( !parent )
        {
          cerr << "[ERROR] PARENT NODE NOT FOUND" << endl;
          return static_cast<int>( kv::constants::EXIT_CODE::NODE_ERR );
        }

        const node::Path& last = components.back();
        if ( last.type == kv::constants::PATH_TYPE::KEY )
        {
          if ( !parent->is_object() )
          {
            cerr << "[ERROR] PARENT IS NOT OBJECT" << endl;
            return static_cast<int>( kv::constants::EXIT_CODE::NODE_ERR );
          }

          auto& obj = get<kv::Value::Object>( parent->data );
          obj.erase( last.key );
        }
        else if ( last.type == kv::constants::PATH_TYPE::ARRAY )
        {
          if ( !parent->is_array() )
          {
            cerr << "[ERROR] PARENT IS NOT ARRAY" << endl;
            return static_cast<int>( kv::constants::EXIT_CODE::NODE_ERR );
          }

          vector<kv::Value>& arr = get<kv::Value::Array>( parent->data );
          int64_t idx = node::normalize_index( last.index, arr.size() );

          arr.erase( arr.begin() + idx );
        }

        io::write( filename, root );
        return 0;
      }
      catch ( const exception& e )
      {
        cerr << "[ERROR] " << e.what() << endl;
        return static_cast<int>( kv::constants::EXIT_CODE::IO_ERR );
      }
    }

    //  █▀█ █▀▄ █▀▄ █▀▄ █▀█ █ █
    //  █▀█ █▀▄ █▀▄ █▀▄ █▀█  █
    //  ▀ ▀ ▀ ▀ ▀ ▀ ▀ ▀ ▀ ▀  ▀
    //  ------------------------
    //
    else if ( command == "array" )
    {
      if ( args.size() < 4 )
      {
        cerr << "[ERROR] BAD ARRAY SUBCOMMAND" << endl;
        return static_cast<int>( kv::constants::EXIT_CODE::ARGUMENTS_ERR );
      }

      string array_cmd = args[2];
      vector<string> array_args( args.begin() + 3, args.end() );

      return cli::array_cmd( filename, array_cmd, array_args );
    }

    // +---------+
    // |  ▄▀▀▀▄  |
    // |    ▀▀   |
    // |    ▀    |
    // +---------+
    //
    else
    {
      cerr << "[ERROR] UNKNOWN COMMAND: " << command << endl;
      return static_cast<int>( kv::constants::EXIT_CODE::ARGUMENTS_ERR );
    }

    return 0;
  }

} // namespace kv
