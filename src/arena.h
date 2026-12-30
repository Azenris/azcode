#pragma once

#include <cstddef>
#include <new>
#include <utility>

#include "types.h"

template <typename T, u64 PageBytes = 64 * 1024>
class PagedArena
{
	static_assert( PageBytes > sizeof( void * ) );
	static_assert( alignof( T ) <= alignof( std::max_align_t ) );

	struct Slot
	{
		alignas( T ) std::byte storage[ sizeof( T ) ];
		Slot *nextFree;
		bool alive;
	};

	static constexpr u64 SlotsPerPage = ( PageBytes - sizeof( void * ) ) / sizeof( Slot );
	static_assert( SlotsPerPage > 0 );

	struct Page
	{
		Page *next;
		Slot slots[ SlotsPerPage ];
	};

	Page *pages = nullptr;
	Slot *freeList = nullptr;

	bool allocate_page()
	{
		Page *page = new ( std::nothrow ) Page;
		if ( !page )
			return false;

		page->next = pages;
		pages = page;

		for ( u64 i = 0; i < SlotsPerPage; ++i )
		{
			Slot &slot = page->slots[ i ];
			slot.nextFree = freeList;
			slot.alive = false;
			freeList = &slot;
		}

		return true;
	}

public:
	PagedArena() = default;

	~PagedArena()
	{
		clear();
	}

	PagedArena( const PagedArena & ) = delete;
	PagedArena & operator = ( const PagedArena & ) = delete;

	template <typename... Args>
	T *create( Args &&... args )
	{
		if ( !freeList && !allocate_page() )
			return nullptr;

		Slot *slot = freeList;
		freeList = slot->nextFree;

		T *object = new ( static_cast<void *>( slot->storage ) ) T( std::forward<Args>( args )... );
		slot->alive = true;
		return object;
	}

	void destroy( T *object )
	{
		if ( !object )
			return;

		Slot *slot = reinterpret_cast<Slot *>( reinterpret_cast<std::byte *>( object ) - offsetof( Slot, storage ) );
		if ( !slot->alive )
			return;

		object->~T();
		slot->alive = false;
		slot->nextFree = freeList;
		freeList = slot;
	}

	void clear()
	{
		Page *page = pages;
		while ( page )
		{
			for ( u64 i = 0; i < SlotsPerPage; ++i )
			{
				Slot &slot = page->slots[ i ];
				if ( slot.alive )
				{
					std::launder( reinterpret_cast<T *>( slot.storage ) )->~T();
					slot.alive = false;
				}
			}

			Page *next = page->next;
			delete page;
			page = next;
		}

		pages = nullptr;
		freeList = nullptr;
	}
};
