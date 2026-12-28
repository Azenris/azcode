
#include <filesystem>

#include "os.h"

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
	std::fstream file( interpreter->run( arg ).get_as_string( interpreter, arg ), std::ios_base::in );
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
	std::string data = interpreter->run( arg ).get_as_string( interpreter, arg );
	i64 size = static_cast<i64>( data.size() );
	value.file->write( data.data(), data.size() );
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