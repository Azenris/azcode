
#include <algorithm>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <string>
#include <string_view>

#include "os_module.h"
#include "interpreter.h"

Value BuiltInNode_Struct_OS_MkDir( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "mkdir", args, 1 );
	Arg arg = &args->children[ 0 ];
	std::string path = interpreter->run( arg ).get_as_string( interpreter, arg );
	if ( path == "" )
		return false;
	return std::filesystem::create_directories( path );
}

Value BuiltInNode_Struct_OS_Rm( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "rm", args, 1 );
	Arg arg = &args->children[ 0 ];
	std::string path = interpreter->run( arg ).get_as_string( interpreter, arg );
	if ( path == "" )
		return false;
	std::filesystem::remove_all( path );
	return true;
}

Value BuiltInNode_Struct_OS_Open( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;

	std::string filename;
	std::ios_base::openmode mode;

	switch ( args->children.size() )
	{
	case 1:
		{
			Arg arg = &args->children[ 0 ];
			filename = interpreter->run( arg ).get_as_string( interpreter, arg );
			if ( std::filesystem::exists( filename ) )
				mode = std::ios_base::in | std::ios_base::out;
			else
				mode = std::ios_base::out;
		}
		break;

	case 2:
		{
			Arg arg = &args->children[ 0 ];
			filename = interpreter->run( arg ).get_as_string( interpreter, arg.next() );
			mode = (std::ios_base::openmode)interpreter->run( arg ).get_as_i32( interpreter, arg );
		}
		break;

	default:
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "open received incorrect arguments." );
	}

	mode |= std::ios_base::binary;

	std::filesystem::create_directories( std::filesystem::path( filename ).parent_path().string() );

	std::fstream file( filename, mode );

	if ( !file.is_open() )
		return nullptr;

	return { filename, file };
}

Value BuiltInNode_Struct_OS_Close( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "close", args, 1 );
	Arg arg = &args->children[ 0 ];
	Value &value = interpreter->run( arg ).deref();
	if ( value.type != ValueType::File )
		interpreter->fatal( RESULT_CODE_VALUE_NOT_A_FILE, args, "close called on a value that is not a file." );
	value.file->close();
	value.file = nullptr;
	return true;
}

Value BuiltInNode_Struct_OS_Exists( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "exists", args, 1 );
	Arg arg = &args->children[ 0 ];
	std::string path = interpreter->run( arg ).get_as_string( interpreter, arg );
	if ( path == "" )
		return false;
	return std::filesystem::exists( path );
}

Value BuiltInNode_Struct_OS_FileSize( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "file_size", args, 1 );
	Arg arg = &args->children[ 0 ];
	Value &value = interpreter->run( arg ).deref();
	if ( value.type == ValueType::File )
	{
		std::streampos current = value.file->tellg();
		value.file->seekg( 0, std::ios::end );
		std::streampos filesize = value.file->tellg();
		value.file->seekg( current, std::ios::beg );
		return static_cast<i64>( filesize );
	}
	return static_cast<i64>( std::filesystem::file_size( value.get_as_string( interpreter, arg ) ) );
}

Value BuiltInNode_Struct_OS_Read( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "read", args, 2 );
	Arg arg = &args->children[ 0 ];
	Value &value = interpreter->run( arg.next() ).deref();
	if ( value.type != ValueType::File )
		interpreter->fatal( RESULT_CODE_VALUE_NOT_A_FILE, args, "read called on a value that is not a file." );
	if ( !value.file || !value.file->is_open() )
		return nullptr;
	i64 bytes = interpreter->run( arg ).get_as_i64( interpreter, arg );
	if ( bytes <= 0 )
		return std::string();
	std::string data( static_cast<size_t>( bytes ), '\0' );
	value.file->read( data.data(), static_cast<std::streamsize>( bytes ) );
	data.resize( static_cast<size_t>( value.file->gcount() ) );
	return data;
}

Value BuiltInNode_Struct_OS_ReadLine( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "read_line", args, 1 );
	Arg arg = &args->children[ 0 ];
	Value &value = interpreter->run( arg ).deref();
	if ( value.type != ValueType::File )
		interpreter->fatal( RESULT_CODE_VALUE_NOT_A_FILE, args, "read_line called on a value that is not a file." );
	if ( !value.file || !value.file->is_open() )
		return nullptr;
	std::string line;
	if ( !std::getline( *value.file, line ) )
		return std::string();
	if ( !line.empty() && line.back() == '\r' )
		line.pop_back();
	return line;
}

Value BuiltInNode_Struct_OS_ReadFile( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "read_file", args, 1 );
	Arg arg = &args->children[ 0 ];
	std::fstream file( interpreter->run( arg ).get_as_string( interpreter, arg ), std::ios_base::in | std::ios_base::binary );
	if ( !file.is_open() )
		return nullptr;
	std::string ret = std::string( ( std::istreambuf_iterator<char>( file ) ), std::istreambuf_iterator<char>() );
	file.close();
	return ret;
}

Value BuiltInNode_Struct_OS_Write( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "write", args, 2 );
	Arg arg = &args->children[ 0 ];
	Value &value = interpreter->run( arg.next() ).deref();
	if ( value.type != ValueType::File )
		interpreter->fatal( RESULT_CODE_VALUE_NOT_A_FILE, args, "write called on a value that is not a file." );
	Value dataValue = interpreter->run( arg );
	Value &data = dataValue.deref();
	if ( data.type == ValueType::Binary )
	{
		i64 size = static_cast<i64>( data.binary.size() );
		value.file->write( reinterpret_cast<const char *>( data.binary.data() ), static_cast<std::streamsize>( data.binary.size() ) );
		return size;
	}
	std::string text = data.get_as_string( interpreter, arg );
	i64 size = static_cast<i64>( text.size() );
	value.file->write( text.data(), static_cast<std::streamsize>( text.size() ) );
	return size;
}

Value BuiltInNode_Struct_OS_WriteLine( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "write_line", args, 2 );
	Arg arg = &args->children[ 0 ];
	Value &value = interpreter->run( arg.next() ).deref();
	if ( value.type != ValueType::File )
		interpreter->fatal( RESULT_CODE_VALUE_NOT_A_FILE, args, "write_line called on a value that is not a file." );
	std::string data = interpreter->run( arg ).get_as_string( interpreter, arg );
	data += '\n';
	i64 size = static_cast<i64>( data.size() );
	value.file->write( data.data(), data.size() );
	return size;
}

static std::tm os_local_time()
{
	std::time_t now = std::time( nullptr );
	std::tm localTime{};

#ifdef _WIN32
	localtime_s( &localTime, &now );
#else
	localtime_r( &now, &localTime );
#endif

	return localTime;
}

static void os_append_padded( std::string &out, i32 value, u64 width )
{
	std::string digits = std::to_string( value );
	if ( digits.size() < width )
		out.append( width - digits.size(), '0' );
	out += digits;
}

static std::string os_format_datetime( const std::tm &tm, const std::string &format, bool date )
{
	std::string out;
	out.reserve( format.size() + 8 );

	for ( u64 i = 0; i < format.size(); )
	{
		if ( date )
		{
			if ( format.compare( i, 4, "YYYY" ) == 0 )
			{
				os_append_padded( out, tm.tm_year + 1900, 4 );
				i += 4;
				continue;
			}
			if ( format.compare( i, 2, "YY" ) == 0 )
			{
				os_append_padded( out, ( tm.tm_year + 1900 ) % 100, 2 );
				i += 2;
				continue;
			}
			if ( format.compare( i, 2, "MM" ) == 0 )
			{
				os_append_padded( out, tm.tm_mon + 1, 2 );
				i += 2;
				continue;
			}
			if ( format.compare( i, 2, "DD" ) == 0 )
			{
				os_append_padded( out, tm.tm_mday, 2 );
				i += 2;
				continue;
			}
		}
		else
		{
			if ( format.compare( i, 2, "HH" ) == 0 )
			{
				os_append_padded( out, tm.tm_hour, 2 );
				i += 2;
				continue;
			}
			if ( format.compare( i, 2, "MM" ) == 0 )
			{
				os_append_padded( out, tm.tm_min, 2 );
				i += 2;
				continue;
			}
			if ( format.compare( i, 2, "SS" ) == 0 )
			{
				os_append_padded( out, tm.tm_sec, 2 );
				i += 2;
				continue;
			}
		}

		out += format[ i ];
		++i;
	}

	return out;
}

Value BuiltInNode_Struct_OS_GetTime( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "get_time", args, 1 );
	Arg arg = &args->children[ 0 ];
	std::string format = interpreter->run( arg ).get_as_string( interpreter, arg );
	return os_format_datetime( os_local_time(), format, false );
}

Value BuiltInNode_Struct_OS_GetDate( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "get_date", args, 1 );
	Arg arg = &args->children[ 0 ];
	std::string format = interpreter->run( arg ).get_as_string( interpreter, arg );
	return os_format_datetime( os_local_time(), format, true );
}

Value BuiltInNode_Struct_OS_GetTimer( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "get_timer", args, 0 );
	const auto now = std::chrono::steady_clock::now().time_since_epoch();
	return static_cast<i64>( std::chrono::duration_cast<std::chrono::milliseconds>( now ).count() );
}

static DirectoryEntryType os_directory_entry_type( std::filesystem::file_type type )
{
	switch ( type )
	{
	case std::filesystem::file_type::regular: return DirectoryEntryType::RegularFile;
	case std::filesystem::file_type::directory: return DirectoryEntryType::Directory;
	case std::filesystem::file_type::symlink: return DirectoryEntryType::Symlink;
	case std::filesystem::file_type::block: return DirectoryEntryType::Block;
	case std::filesystem::file_type::character: return DirectoryEntryType::Character;
	case std::filesystem::file_type::fifo: return DirectoryEntryType::Fifo;
	case std::filesystem::file_type::socket: return DirectoryEntryType::Socket;
	default: return DirectoryEntryType::Unknown;
	}
}

static const char * os_directory_entry_type_name( DirectoryEntryType type )
{
	switch ( type )
	{
	case DirectoryEntryType::RegularFile: return "file";
	case DirectoryEntryType::Directory: return "directory";
	case DirectoryEntryType::Symlink: return "symlink";
	case DirectoryEntryType::Block: return "block";
	case DirectoryEntryType::Character: return "character";
	case DirectoryEntryType::Fifo: return "fifo";
	case DirectoryEntryType::Socket: return "socket";
	case DirectoryEntryType::Unknown: return "unknown";
	}

	return "unknown";
}

Value BuiltInNode_Struct_OS_List( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	if ( args->children.size() < 1 || args->children.size() > 3 )
		interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "list received incorrect arguments." );

	Value entries( ValueType::Arr );

	Arg pathArg = &args->children[ 0 ];
	std::string path = interpreter->run( pathArg ).get_as_string( interpreter, pathArg );
	if ( path.empty() )
		return entries;

	bool recursive = false;
	if ( args->children.size() >= 2 )
	{
		Arg recursiveArg = &args->children[ 1 ];
		recursive = interpreter->run( recursiveArg ).get_as_bool( interpreter, recursiveArg );
	}

	bool filterType = false;
	DirectoryEntryType typeFilter = DirectoryEntryType::Unknown;
	if ( args->children.size() == 3 )
	{
		Arg typeArg = &args->children[ 2 ];
		i32 type = interpreter->run( typeArg ).get_as_i32( interpreter, typeArg );
		if ( type < static_cast<i32>( DirectoryEntryType::RegularFile ) || type > static_cast<i32>( DirectoryEntryType::Unknown ) )
			interpreter->fatal( RESULT_CODE_INVALID_ARGS_BUILTIN_FUNC, args, "list received an invalid directory entry type." );
		filterType = true;
		typeFilter = static_cast<DirectoryEntryType>( type );
	}

	std::error_code error;
	if ( !std::filesystem::is_directory( path, error ) || error )
		return entries;

	const std::filesystem::path root = std::filesystem::path( path ).lexically_normal();

	auto add_entry = [&]( const std::filesystem::directory_entry &entry )
	{
		std::error_code statusError;
		std::filesystem::file_type fileType = entry.symlink_status( statusError ).type();
		if ( statusError )
			fileType = std::filesystem::file_type::unknown;

		DirectoryEntryType entryType = os_directory_entry_type( fileType );
		if ( filterType && entryType != typeFilter )
			return;

		std::filesystem::path name = entry.path().lexically_relative( root );
		if ( name.empty() )
			name = entry.path().filename();

		entries.arr.push_back( Value( name.generic_string(), entryType ) );
	};

	const auto options = std::filesystem::directory_options::skip_permission_denied;

	if ( recursive )
	{
		std::filesystem::recursive_directory_iterator iter( root, options, error );
		if ( error )
			return entries;

		const std::filesystem::recursive_directory_iterator end;
		while ( iter != end )
		{
			add_entry( *iter );
			iter.increment( error );
			if ( error )
				break;
		}
	}
	else
	{
		std::filesystem::directory_iterator iter( root, options, error );
		if ( error )
			return entries;

		const std::filesystem::directory_iterator end;
		while ( iter != end )
		{
			add_entry( *iter );
			iter.increment( error );
			if ( error )
				break;
		}
	}

	std::ranges::sort( entries.arr, []( const Value &lhs, const Value &rhs )
	{
		return lhs.valueString < rhs.valueString;
	} );

	return entries;
}

Value BuiltInNode_Struct_OS_EntryType( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "entry_type", args, 1 );
	Arg arg = &args->children[ 0 ];
	Value &value = interpreter->run( arg ).deref();
	if ( value.type == ValueType::DirectoryEntry )
		return std::string( os_directory_entry_type_name( value.directoryEntryType ) );
	if ( value.type == ValueType::Arr && value.map.find( "name"_k ) != value.map.end() )
		return std::string( os_directory_entry_type_name( DirectoryEntryType::Directory ) );
	interpreter->fatal( RESULT_CODE_VALUE_NOT_A_DIRECTORY_ENTRY, args, "entry_type called on a value that is not a directory entry." );
}

static Value os_build_structure( const std::filesystem::path &folder )
{
	Value entries( ValueType::Arr );

	std::error_code error;
	std::filesystem::directory_iterator iter( folder, std::filesystem::directory_options::skip_permission_denied, error );
	if ( error )
		return entries;

	const std::filesystem::directory_iterator end;
	while ( iter != end )
	{
		const std::filesystem::directory_entry &entry = *iter;
		std::error_code statusError;
		std::filesystem::file_type fileType = entry.symlink_status( statusError ).type();
		if ( statusError )
			fileType = std::filesystem::file_type::unknown;

		DirectoryEntryType entryType = os_directory_entry_type( fileType );
		std::string name = entry.path().filename().generic_string();

		if ( entryType == DirectoryEntryType::Directory )
		{
			Value subFolder = os_build_structure( entry.path() );
			subFolder.valueString = name;
			subFolder.map[ "name"_k ] = name;
			entries.arr.push_back( std::move( subFolder ) );
		}
		else
		{
			entries.arr.push_back( Value( name, entryType ) );
		}

		iter.increment( error );
		if ( error )
			break;
	}

	std::ranges::sort( entries.arr, []( const Value &lhs, const Value &rhs )
	{
		return lhs.valueString < rhs.valueString;
	} );

	return entries;
}

Value BuiltInNode_Struct_OS_Structure( Interpreter *interpreter, Value &self, Node *args )
{
	(void)self;
	interpreter->expect_arg( "structure", args, 1 );
	Arg pathArg = &args->children[ 0 ];
	std::string path = interpreter->run( pathArg ).get_as_string( interpreter, pathArg );
	if ( path.empty() )
		return Value( ValueType::Arr );

	std::error_code error;
	if ( !std::filesystem::is_directory( path, error ) || error )
		return Value( ValueType::Arr );

	return os_build_structure( std::filesystem::path( path ).lexically_normal() );
}