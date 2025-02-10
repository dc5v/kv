#pragma once

namespace kv
{
  namespace constants
  {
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
  } // namespace constants


} // namespace kv