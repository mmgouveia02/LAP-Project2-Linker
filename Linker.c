/*
 max width = 100 columns
 tab = 4 spaces
 01234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789
 */

/*	Linguagens e Ambientes de Programaco - Projeto de 2022/2023

 Let's write a linker

 AUTHORS IDENTIFICATION

	Student 1: 63739, António Festas
	Student 2: 64922, Manuel Gouveia

 Comments:

 ?????????????????????????
 ?????????????????????????
 ?????????????????????????
 ?????????????????????????
 ?????????????????????????
 ?????????????????????????


 Place here the names and numbers of the authors, plus some comments, as
 Ä€ asked in the listing of the project. Do not deliver an anonymous file with
 unknown authors.
 */

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define KIND_VARIABLE 'V'
#define KIND_FUNCTION 'F'

#define IN_STATUS_PRIVATE 'P'
#define IN_STATUS_PUBLIC 'X'
#define IN_STATUS_UNDEFINED 'U'

#define OUT_STATUS_ABSOLUTE 'A'
#define OUT_STATUS_ERROR 'E'

#define MAX_NAME 64
#define MAX_OBJECT_FILE 10
#define MAX_OBJECT_ENTRY 100
#define MAX_CODE_ENTRY 100
#define MAX_LINE 1024

#define isInstruction(i) ((i) >= 0)
#define isNameRef(i) ((i) < 0)

typedef char Line[MAX_LINE];

typedef int EntryNumber;
typedef char Kind;
typedef char Status;
typedef int Address;
typedef char Name[MAX_NAME + 1];
typedef int Instruction;

typedef struct
{
	Kind kind;
	Name name;

	EntryNumber in_number;
	Status in_status;
	Address in_address;

	EntryNumber out_number;
	Status out_status;
	Address out_address;

	int instructions_size;

	int valid;
	int checked;
	int module;
} NameEntry;

typedef struct {
	int code;

	int module;
	NameEntry *entry;
} Code;


//
// Debug & Utils
//
void print_entries(NameEntry *entries, int size)
{
	for (int i = 0; i < size; i++)
	{
		printf("==========%03d==========\n", i);
		printf("\tIn Status: %c\n", entries[i].in_status);
		printf("\tIn Address: %04d\n", entries[i].in_address);
		printf("\tIn Number: %04d\n", entries[i].in_number);

		printf("\tOut Status: %c\n", entries[i].out_status);
		printf("\tOut Address: %04d\n", entries[i].out_address);

		printf("\tKind: %c\n", entries[i].kind);
		printf("\tName: %s\n", entries[i].name);
		printf("\tModule: %d\n", entries[i].module);
		printf("\tInstructions Size: %d\n", entries[i].instructions_size);

		printf("\tValid: %d\n", entries[i].valid);
		printf("\tChecked: %d\n", entries[i].checked);
	}
}

// Encontrar uma entry com uma posiçao relativa a um modulo
NameEntry *find_entry(NameEntry *entries, int size, int module, int pos)
{
	for (int i = 0; i < size; i++)
	{
		if (entries[i].module == module && entries[i].in_number == pos)
		{
			return (&entries[i]);
		}
	}
	return (NULL);
}

//
// Input Parser
//
void parse_input(NameEntry *entries, int *e_size, Code *code, int *c_size)
{
	int current_module = -1;
	Line s;
	while (fgets(s, MAX_LINE, stdin) != NULL)
	{
		if (strncmp(s, "---", 3) == 0)
			current_module++;
		else if (strlen(s) > 14) // Entry
		{
			entries[*e_size].out_address = 0;
			entries[*e_size].out_number = -1;
			entries[*e_size].out_status = OUT_STATUS_ERROR;
			entries[*e_size].valid = 1;
			entries[*e_size].checked = 0;
			entries[*e_size].module = current_module;
			entries[*e_size].instructions_size = 0;
			memset(entries[*e_size].name, 0, MAX_NAME);
			sscanf(s, "%d %c %c %d %s",
				   &entries[*e_size].in_number,
				   &entries[*e_size].kind,
				   &entries[*e_size].in_status,
				   &entries[*e_size].in_address,
				   entries[*e_size].name);
			*e_size += 1;
		}
		else // Code
		{
			sscanf(s, "%d", &code[*c_size].code);
			code[*c_size].module = current_module;
			code[*c_size].entry = NULL;
			*c_size += 1;
		}
	}
}

//
// Linker
//
void linker(NameEntry *entries, int e_size, Code *code, int c_size)
{
	int current_var_mem_pos = 0;

	// Associate negative instructions
	for (int c = 0; c < c_size; c++)
	{
		if (code[c].code < 0) {
			for (int e = 0; e < e_size; e++)
				code[c].entry = find_entry(entries, e_size, code[c].module, code[c].code * -1);
		}
	}

	// Calcular os endereços das funçoes
	NameEntry *functions[MAX_OBJECT_ENTRY];
	int functions_s = 0;

	for (int i = 0; i < e_size; i++)
	{
		if (entries[i].kind != KIND_FUNCTION || entries[i].in_status == IN_STATUS_UNDEFINED) continue;
		functions[functions_s++] = &entries[i];
	}

	int c = 0;
	int ent = 0;
	for (; ent + 1 < functions_s; ent++)
	{
		while (code[c].module == functions[ent]->module && c < c_size && functions[ent]->in_address + functions[ent]->instructions_size * 4 != functions[ent + 1]->in_address)
		{
			functions[ent]->instructions_size++;
			c++;
		}
	}
	while (c < c_size)
	{
		functions[ent]->instructions_size++;
		c++;
	}

	// Name substitution
	for (int i = 0; i < e_size; i++)
	{
		NameEntry *current_entry = &entries[i];

		current_entry->checked = 1;
		if (!current_entry->valid) continue;
		if (current_entry->kind == KIND_VARIABLE)
		{
			if (current_entry->in_status == IN_STATUS_PRIVATE)
			{
				current_entry->checked = 1;
				current_entry->out_status = OUT_STATUS_ABSOLUTE;
				current_entry->out_address = current_var_mem_pos;
				current_var_mem_pos += 4;
			}
			else if (current_entry->in_status == IN_STATUS_UNDEFINED)
			{
				int defs = 0;
				int e = 0;
				for (; e < e_size; e++)
				{
					if (entries[e].kind != KIND_VARIABLE || entries[e].checked) continue;
					if (strncmp(entries[e].name, current_entry->name, strlen(current_entry->name)) == 0)
					{
						if (entries[e].in_status == IN_STATUS_PUBLIC && entries[e].module != current_entry->module)
						{
							entries[e].checked = 1;
							entries[e].valid = 0;
							defs++;
						}
						else if (entries[e].in_status == IN_STATUS_UNDEFINED && entries[e].module != current_entry->module)
						{
							entries[e].checked = 1;
							entries[e].valid = 0;
						}
					}
				}
				if (defs == 1)
				{
					current_entry->out_status = OUT_STATUS_ABSOLUTE;
					current_entry->out_address = current_var_mem_pos;
					current_var_mem_pos += 4;
				}
			}
			else if (current_entry->in_status == IN_STATUS_PUBLIC)
			{
				int defs = 0;
				for (int e = 0; e < e_size; e++)
				{
					if (entries[e].kind != KIND_VARIABLE || entries[e].checked) continue;
					if (strncmp(entries[e].name, current_entry->name, strlen(current_entry->name)) == 0)
					{
						if (entries[e].in_status == IN_STATUS_PUBLIC && entries[e].module != current_entry->module)
						{
							entries[e].checked = 1;
							entries[e].valid = 0;
							defs++;
						}
						else if (entries[e].in_status != IN_STATUS_PRIVATE)
						{
							entries[e].valid = 0;
						}
					}
				}
				if (defs == 0)
				{
					current_entry->out_status = OUT_STATUS_ABSOLUTE;
					current_entry->out_address = current_var_mem_pos;
					current_var_mem_pos += 4;
				}
			}
		}
		else // KIND_FUNCTION
		{
			if (current_entry->in_status == IN_STATUS_PRIVATE)
			{
				current_entry->out_status = OUT_STATUS_ABSOLUTE;
				int acc = 0;
				for (int b = i; b > 0; b--)
				{
					if (entries[b].kind == KIND_FUNCTION && entries[b].in_status != IN_STATUS_UNDEFINED) {
						// É Funçao
						acc += entries[b].instructions_size * 4;
					}
				}

				current_entry->out_address = acc;
			}

			else if (current_entry->in_status == IN_STATUS_UNDEFINED)
			{
				int defs = 0;
				for (int f = 0; f < e_size; f++)
				{
					if (entries[f].kind != KIND_FUNCTION) continue;
					if (strncmp(entries[f].name, current_entry->name, strlen(current_entry->name)) == 0)
					{
						if (entries[f].in_status == IN_STATUS_PUBLIC && entries[f].module != current_entry->module)
						{
							entries[f].checked = 1;
							entries[f].valid = 0;
							defs++;
						}
						else if (entries[f].in_status == IN_STATUS_UNDEFINED && entries[f].module != current_entry->module)
						{
							entries[f].checked = 1;
							entries[f].valid = 0;
						}
					}
				}
				if (defs == 1)
				{
					current_entry->out_status = OUT_STATUS_ABSOLUTE;
					int f = 0;
					for (; f < e_size; f++)
					{
 						if (entries[f].kind == KIND_FUNCTION &&
						strncmp(entries[f].name, current_entry->name, strlen(current_entry->name)) == 0 &&
						entries[f].module != current_entry->module &&
						entries[f].in_status == IN_STATUS_PUBLIC) {
							break;
						}
					}
					int acc = 0;
					for (int b = f - 1; b > 0; b--)
					{
						if (entries[b].kind == KIND_FUNCTION && entries[b].in_status != IN_STATUS_UNDEFINED) {
							// É Funçao
							acc += entries[b].instructions_size * 4;
						}
					}
					current_entry->out_address = acc;
				}
			}
			else if(current_entry->in_status == IN_STATUS_PUBLIC)
			{
				int defs = 0;
				for (int f = 0; f < e_size; f++)
				{
					if (entries[f].kind != KIND_FUNCTION) continue;
					if (strncmp(entries[f].name, current_entry->name, strlen(current_entry->name)) == 0)
					{
						if (entries[f].module != current_entry->module)
						{
							entries[f].checked = 1;
							entries[f].valid = 0;
							defs++;
						}
					}
				}
				if (defs == 0)
				{
					current_entry->out_status = OUT_STATUS_ABSOLUTE;
					int acc = 0;
					for (int b = i - 1; b > 0; b--)
					{
						if (entries[b].kind == KIND_FUNCTION && entries[b].in_status != IN_STATUS_UNDEFINED) {
							// É Funçao
							acc += entries[b].instructions_size * 4;
						}
					}
					current_entry->out_address = acc;
				}
			}
		}
	}
}

//
// Output
//

void print_output(NameEntry *entries, int e_size, Code *code, int c_size)
{
	printf("+++\n");
	int index = 1;
	for (int i = 0; i < e_size; i++)
	{
		if (entries[i].valid)
		{
			printf("%04d %c %c %04d %s\n", index, entries[i].kind,
				   entries[i].out_status, entries[i].out_address, entries[i].name);
			index++;
		}
	}
	for (int i = 0; i < c_size; i++)
	{
		if (code[i].code < 0)
		{
			char temp[5];
			if (code[i].entry)
				sprintf(temp, "%04d", code[i].entry->out_address);
			else 
				sprintf(temp, "%04d", code[i].code * -1);
			printf("%5s\n", temp);
		}
		else
			printf("%5d\n", code[i].code);
	}
}

int main(void)
{
	NameEntry entries[MAX_OBJECT_ENTRY * 7];
	int n_entries = 0;
	Code code[MAX_CODE_ENTRY * 7];
	int n_code = 0;

	parse_input(entries, &n_entries, code, &n_code);
	linker(entries, n_entries, code, n_code);
	print_output(entries, n_entries, code, n_code);
	return 0;
}