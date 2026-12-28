# Makes a gzip copy of a web file. The copy keeps its name, so the names of the embedded symbols stay the same
file(ARCHIVE_CREATE OUTPUT ${OUTPUT} PATHS ${INPUT} FORMAT raw COMPRESSION GZip COMPRESSION_LEVEL 9 MTIME 0)
