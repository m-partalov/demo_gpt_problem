//
//  surf_buffer.h
//  West3D
//
//  Created by Andrey Kunitsyn on 4/1/13.
//
//

#ifndef __West3D__surf_buffer__
#define __West3D__surf_buffer__

#include "surf_defs.h"
#include "sqc/sqc_defs.h"

#include <iterator>

NAMESPACE_SURF

struct dx_context_data;
struct surf_batching;

class surf_buffer  {
protected:
    size_t  m_size;
    explicit surf_buffer(size_t size);
    virtual ~surf_buffer();
public:
    size_t  get_memory_usage() const { return m_size; }
    virtual void    set_debug_name(const char* name) = 0;
};

struct surf_vertex_declaration {
    SSTL_DECLARE_BASIC_OBJECT(surf_vertex_declaration)
public:
    size_t  vsize;
    struct component {
        SSTL_DECLARE_BASIC_OBJECT(component)
    public:
        component() : name_hash(0) {}
        enum type_t {
            type_float,
            type_byte
        } type;
        size_t  amount;
        size_t  offset;
        surf_ddword name_hash;
        size_t get_amount() const { return amount;}
        size_t get_offset() const { return offset;}
        surf_string get_type_name() const;
        surf_ddword get_name_hash() const { return name_hash;}
        
        bool operator == (const component& b) const { return type==b.type && amount == b.amount && offset == b.offset; }
    };
    typedef std::map<surf_string,component> components_t;
    
    components_t components;
    const component* get_component( const char* name ) const {
        components_t::const_iterator it = components.find(name);
        if (it!=components.end()) return &it->second;
        return 0;
    }
#ifndef SQC_EXPORTER
    sqc::sqc_string_list get_components_names() const {
        sqc::sqc_string_list ret_val;
        for( components_t::const_iterator it = components.begin(); it != components.end() ; ++it)
        {
            ret_val.push_back(it->first);
        }
        return ret_val;
    }
#endif
    long start_bone;
    long count_bones;
    long bones_per_vertex;
    size_t get_vertex_size() const { return vsize;}
    long get_start_bone() const { return start_bone;}
    long get_count_bones() const { return count_bones;}
    long get_bones_per_vertex() const { return bones_per_vertex;}
    
    surf_vertex_declaration() : vsize(0),start_bone(0),count_bones(0),bones_per_vertex(4) {}
    void add_component(const char* name, size_t offset, component::type_t type, size_t amount);
};

class surf_vbuffer : public surf_buffer {
private:
    surf_vertex_declaration m_decl;
protected:
    explicit surf_vbuffer( size_t size );
public:
    void    set_vertex_size( size_t size );
    void    add_vertex_component( const char* name, size_t offset, surf_vertex_declaration::component::type_t type, size_t amount );
    void set_declaration( const surf_vertex_declaration& decl) { m_decl = decl; }
    const surf_vertex_declaration& get_declaration() const  { return m_decl; }
};


class surf_ibuffer : public surf_buffer {
private:
    surf_primitives_type    m_primitives_type;
protected:
    explicit surf_ibuffer( size_t size  , surf_primitives_type prim_type );
public:
    size_t  indexes_amount() const ;
    size_t  triangles_amount() const;
    surf_primitives_type get_primitives_type() const  { return m_primitives_type; }
};

class surf_uniforms_buffer : public surf_buffer {
private:
protected:
    explicit surf_uniforms_buffer( size_t size );
public:
    
    
    virtual void* lock(bool readonly) = 0;
    virtual void unlock() = 0;
};

template<typename _Type, bool readonly>
struct surf_uniforms_buffer_placement_traits
{};

template<typename _Type>
struct surf_uniforms_buffer_placement_traits<_Type, true>
{
	struct const_iterator_t : public std::iterator<std::input_iterator_tag, const _Type>
	{
		typedef std::iterator<std::input_iterator_tag, const _Type> base_type;

		typedef typename base_type::value_type value_type;
		typedef typename base_type::difference_type difference_type;
		typedef typename base_type::pointer pointer;
		typedef typename base_type::reference reference;
		typedef typename base_type::iterator_category iterator_category;

		const_iterator_t(pointer d, size_t stride)
		: data(d)
		, stride(stride)
		{}

		pointer operator * () const { return data; }
		pointer operator -> () const { return data; }

		const_iterator_t & operator++ ()
		{
			data += stride;
			return *this;
		}

		const_iterator_t operator++ (int)
		{
			const_iterator_t ret = *this;
			++(*this);
			return ret;
		}

		bool operator == (const const_iterator_t & other) const { return data == other.data; }
		bool operator != (const const_iterator_t & other) const { return !(*this == other); }

	private:

		pointer data;
		size_t stride;
	};

	typedef const_iterator_t iterator;
	typedef typename iterator::pointer pointer;
	typedef const surf::surf_byte * pointer_raw;
};

template<typename _Type>
struct surf_uniforms_buffer_placement_traits<_Type, false>
{
	struct iterator_t : public std::iterator<std::output_iterator_tag, _Type>
	{
		typedef std::iterator<std::output_iterator_tag, _Type> base_type;

		typedef typename base_type::value_type value_type;
		typedef typename base_type::difference_type difference_type;
		typedef typename base_type::pointer pointer;
		typedef typename base_type::reference reference;
		typedef typename base_type::iterator_category iterator_category;

		iterator_t(pointer d, size_t stride)
		: data(d)
		, stride(stride)
		{}

		pointer operator * () { return data; }
		pointer operator -> () { return data; }

		iterator_t & operator++ ()
		{
			data += stride;
			return *this;
		}

		iterator_t operator++ (int)
		{
			iterator_t ret = *this;
			++(*this);
			return ret;
		}

		bool operator == (const iterator_t & other) const { return data == other.data; }
		bool operator != (const iterator_t & other) const { return !(*this == other); }

	private:

		pointer data;
		size_t stride;
	};

	typedef iterator_t iterator;
	typedef typename iterator::pointer pointer;
	typedef surf::surf_byte * pointer_raw;
};


template<typename _Type, bool readonly>
struct surf_uniforms_buffer_placement
{
	typedef typename surf_uniforms_buffer_placement_traits<_Type, readonly>::iterator iterator;
	typedef typename surf_uniforms_buffer_placement_traits<_Type, readonly>::pointer pointer;
	typedef typename surf_uniforms_buffer_placement_traits<_Type, readonly>::pointer_raw pointer_raw;

	surf_uniforms_buffer_placement(surf::surf_uniforms_buffer_ptr buffer,
			size_t offset, size_t stride, size_t size)
	: m_buffer(buffer)
	, offset(offset)
	, stride(stride)
	, size(size)
	, m_raw(buffer->lock(readonly))
	{}

	~surf_uniforms_buffer_placement()
	{
		m_buffer->unlock();
	}

	iterator begin() const
	{
		pointer_raw data = static_cast<pointer_raw>(m_raw) + offset;
		return iterator(reinterpret_cast<pointer>(data), stride / sizeof(_Type));
	}

	iterator end() const
	{
		pointer_raw data = static_cast<pointer_raw>(m_raw) + offset + stride * (size / stride);
		return iterator(reinterpret_cast<pointer>(data), 0);
	}

private:

	surf::surf_uniforms_buffer_ptr m_buffer;

	size_t offset;
	size_t stride;
	size_t size;

	void * m_raw;
};


END_NAMESPACE_SURF

#endif /* defined(__West3D__surf_buffer__) */
