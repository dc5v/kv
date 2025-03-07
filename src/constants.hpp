#include <string>

#ifndef README_HELP
#define README_HELP ""
#endif

#pragma once

using namespace std;

namespace kv
{
  namespace constants
  {
    enum DOC_TYPE
    {
      YAML,
      JSON,
      UNKNOWN
    };

    enum PATH_TYPE
    {
      KEY,
      ARRAY,
      OBJECT
    };

    enum class EXIT_CODE
    {
      SUCCESS = 0,
      NODE_ERR = 1,
      ARGUMENTS_ERR = 2,
      IO_ERR = 3
    };

    inline string doc_type_to_str( DOC_TYPE type )
    {
      switch ( type )
      {
        case JSON:
          return "json";

        case YAML:
          return "yaml";

        case UNKNOWN:
        default:
          return "unknown";
      }
    }

    constexpr const char* HELP = README_HELP;
  } // namespace constants


} // namespace kv