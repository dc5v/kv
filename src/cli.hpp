#pragma once

#include <vector>

#include "constants.hpp"
#include "io.hpp"
#include "node.hpp"

namespace kv
{
  namespace cli
  {
    inline Value* navigate_path( Value& root, const std::vector<node::Path>& components, bool create_parents, size_t depth )
    {
      if ( depth >= components.size() )
      {
        return &root;
      }

      const auto& comp = components[depth];

      if ( comp.type == constants::PATH_TYPE::KEY )
      {
        if ( !root.is_object() )
        {
          if ( !create_parents )
          {
            return nullptr;
          }

          root = Value( Value::Object{} );
        }

        auto& obj = std::get<Value::Object>( root.data );

        return navigate_path( obj[comp.key], components, create_parents, depth + 1 );
      }
      else if ( comp.type == constants::PATH_TYPE::ARRAY )
      {
        if ( !root.is_array() )
        {
          if ( !create_parents )
          {
            return nullptr;
          }

          root = Value( Value::Array{} );
        }
      }

      return nullptr;
    }

  } // namespace cli
} // namespace kv