# SQL Databases

The folder sql gives MMBasic SQL databases: files on the SD card or a USB flash drive that hold tables of rows, which a program adds to, changes, searches and sorts with statements in SQL. The engine is SQLite, the one found in phones and web browsers, so a database made on the Colour Maximite 2 can be read on a PC, and the other way round.

This chapter is about the folder and its program sql.app. The SQL command and the SQL( function, which a BASIC program uses, are described in the User Manual's chapter SQL Databases.

It needs firmware 7.00.00RC6 or later, and runs on every generation. A Generation 1 is slow with databases larger than about 1MB.

## Installing It

Copy the sql folder to the root of the SD card, so that its module is A:/sql/sql.mod: SQL OPEN looks for it there.

{widths: 18,52}
| File | What it is |
|---|---|
| sql.mod | SQLite for MMBasic. SQL OPEN loads it, and SQL CLOSE unloads it |
| sql.app | Runs SQL statements on a database from the command prompt |
| computers.db | A sample database, a table of home computers |
| computers.bas | The User Manual's example program, which reads that table into a structure |

## SQL at the Command Prompt

sql.app runs a statement on a database and shows the rows it gives, a row to a line with a **|** between the columns, with no program to write:

```
RUN "A:/sql/sql.app", A:/sql/computers.db "SELECT name, year FROM computer"
```

The database's name comes first and then the statement, in double quotes. Text inside the statement goes in single quotes. A database that is not there is made. Several statements can be given, with a semicolon after each.

{widths: 20,50}
| Written before the database | What it does |
|---|---|
| -h | Lists the columns' names first |
| -t | Shows the time that each statement took |

A file of statements is run by its name, after an @:

```
RUN "A:/sql/sql.app", A:/data/club.db @A:/data/tables.sql
```

It ends when the statements have been run. Ctrl-C stops it part way.
