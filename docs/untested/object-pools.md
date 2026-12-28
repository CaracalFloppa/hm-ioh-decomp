# Untested: Objects, pools and lists

What the tests of [Objects, pools and lists](../systems/object-pools.md) don't notice, for each source. [README.md](README.md) says how to read it.

## `src/system/objects/ManageList.cpp`

| Function | What can change unnoticed |
|---|---|
| `ManageList::deactivate_all` | the number 65,535 one lower |
| `ManageList::dispose` | a number one higher (2 places) |
| `ManageList::remove_inactive` | the number 65,535 one lower |
| `ManageList::reset` | a number one higher |
| `ManageListNode::ManageListNode` | a number one higher; a value not stored (2 places) |

No session enters `ManageListNode::update`, `ManageListNode::draw`, `ManageListNode::active_set` or the destructors of
`ManageList` and `ManageListNode`.

## `src/system/objects/object_node.cpp`

| Function | What can change unnoticed |
|---|---|
| `ObjectNode::operator new` | a condition reversed |
| `ObjectNode::~ObjectNode` | a value not stored |
| `ObjectPool::update` | a number one higher |
| `ObjectNode::update` | a number one higher |
| `ObjectPool::ObjectPool` | a number that becomes 0 |
| `ObjectPool::~ObjectPool` | a value not stored |
| `ObjectPool::element` | a number one lower |

No session enters the destructors of `ObjectNode` and `ObjectPool`.

## `src/system/objects/object_pool_list.cpp`

| Function | What can change unnoticed |
|---|---|
| `ObjectPoolList::~ObjectPoolList` | a value not stored |
| `ObjectPoolEntry::release` | a value not stored; the call to `ObjectPool::release_all` left out; the call to `ObjectPool::update` left out |

No session enters `HeapArray<ObjectPoolEntry>::begin`, `HeapArray<ObjectPoolEntry>::end`, `HeapArray<ObjectPoolEntry>::size`,
`HeapArray<ObjectPoolEntry>::operator[]` or the destructors of `HeapArray<ObjectPoolEntry>` and `FixedArray<ObjectPoolEntry>`.
