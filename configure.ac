dnl Process this file with autoconf to produce a configure script.
AC_INIT(src/attack.c)
AC_PREREQ(2.13)
AM_INIT_AUTOMAKE(gnucheese, 1.00)
AM_CONFIG_HEADER(src/config.h)

dnl Checks for programs.
AC_PROG_CC
AC_PROG_INSTALL
AC_PROG_AWK
AC_PROG_LN_S
AC_STRUCT_TM
AM_PROG_LEX
AC_PROG_RANLIB

dnl Checks for libraries.

AC_CHECK_LIB([m], [main])
#AC_CHECK_LIB([pthread], [pthread_create])


dnl Checks for header files.

AC_HEADER_STDC

dnl Either we should make these checks fail with an
dnl AC_MSG_ERROR or we should treat missing headers
dnl with #ifdef somehow. (As it stands, it still gives
dnl valuable debugging info for bug reports, but not more.)

AC_CHECK_HEADERS(time.h sys/time.h unistd.h errno.h fcntl.h libintl.h)

dnl Checks for typedefs, structures, and compiler characteristics.
AC_C_CONST
AC_C_VOLATILE
AC_FUNC_REALLOC
AC_HEADER_STDBOOL
AC_C_INLINE
AC_TYPE_SIZE_T
AC_HEADER_TIME
AX_CREATE_STDINT_H(src/GCint.h)

dnl Checks for library functions.
AC_TYPE_SIGNAL
AC_FUNC_MALLOC
AC_FUNC_MEMCMP

dnl See above, how do we treat failure here?
AC_CHECK_FUNCS(gettimeofday isatty getenv strchr strcspn strstr strerror memset strdup strtol)

dnl Check for WIN32

case $host in
       *mingw*) win32='true' ;;
       *)       win32='false' 
                AC_CHECK_LIB([pthread], [pthread_create]);;
     esac

AM_CONDITIONAL([WIN32], [test x$win32 = xtrue])

dnl Check if we have a git repository


if [test -e .git] 
then
	AC_DEFINE([GIT], [], [We have a git repository])
fi

AM_CONDITIONAL([GIT], [test -e .git])

AC_ARG_WITH(builtin-gtb, 
 	AC_HELP_STRING([--with-builtin-gtb],
	[use builtin gtb library (default is NO)]),
	in_gtb=$withval,
	in_gtb=maybe)


dnl Check for gtb library _and_ headers
ex_gtb='false'
AC_CHECK_HEADERS(gtb-probe.h, 
	         AC_CHECK_LIB(gtb, 		      
			      tb_init, 
			      ex_gtb='true', 
			      ex_gtb='false'),
	         ex_gtb='false')

case $in_gtb in
       yes)  use_ex_gtb=false ;;
       no)   
       case $ex_gtb in
       	    true)  use_ex_gtb=true ;;
       	    false)    AC_MSG_ERROR(External gtb library requested but not found.) 
	    	      exit 
	    ;;
	    esac
	    ;;
       maybe)
       case $ex_gtb in
       	    true)  use_ex_gtb=true 
	    	   AC_MSG_NOTICE(External gtb library found. Using it.) 
	    ;;
       	    false) use_ex_gtb=false 
	    	   AC_MSG_NOTICE(External gtb library not found. Using internal one.) 
	    ;;
	    esac
       	    ;;
     esac


AM_CONDITIONAL([GTB], [test x$use_ex_gtb = x"true" ])

AC_CONFIG_FILES(Makefile gtb/Makefile src/Makefile eng/Makefile)
AC_OUTPUT
