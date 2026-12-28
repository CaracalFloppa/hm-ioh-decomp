# system/objects

The object manager: ManageList, the pool object base ObjectNode, ObjectPoolList

Notes: docs/systems/object-pools.md.

Files ([how to read the list](../../README.md#original-files)):

- [`ManageList.cpp`](ManageList.cpp) — Key-ordered intrusive list (base of the object lists)
- [`object_node.cpp`](object_node.cpp) \* — The pool object base ObjectNode and the fixed-block pool ObjectPool its objects live in
- [`object_pool_list.cpp`](object_pool_list.cpp) \* — ObjectPoolList, the object pools a scene owns, and its entries

\* our name for it: the original file's is unknown.
