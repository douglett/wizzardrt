Wizzard-RT
==========

Wizzard lang simple runtime


TODO:
- name checking
	- names can't be keywords or reserved
	- types can't be keywords
	- keyword and reserved validation functions

- float
	- assign to variables
	- parse and assign floats
	- negative numbers
	- convert float to int?
	- convert int to float?
		- maybe runtime can do this?
	- figure out return types

- functions
	- return
		- function types (other than int)
		- default return?
		- require return paths?
		- validate call types

- stdlib
	- inject variables and consts (PI etc)
		- add consts at all
	- add more functions
	- better stdlib implementation

- arrays
	- dim array
		- parse dim
		- allow size expression
		- assignment - brace init?
			- no, later
