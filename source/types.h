#ifndef UC_TYPES_H
#define UC_TYPES_H

/*types kinds*/
enum type_kind_t
{
	U64, S64, U32, S32,
	U16, S16, U8, S8,
	U0, B, NAMED
};

/*reference to a type */
struct type_ref_t
{
	enum type_kind_t kind;
	char *name; /*when it is a named type*/
	unsigned int pointer_depth;
};

#endif
