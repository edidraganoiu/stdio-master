#include <stdio.h>

#include <fcntl.h>
#include <string.h>

#include "so_stdio.h"

#include <unistd.h>

#define BUFSIZE 4096

#define OPTYPE_NOP 0
#define OPTYPE_READ 1
#define OPTYPE_WRITE 2

#define FALSE 0
#define TRUE 1

struct _so_file {
	int fd;
	int bufCursor;
	unsigned char buf[BUFSIZE];
	int bufCurrentSize;
	int canRead;
	int canWrite;
	int lastOpType;
	int fileOffset;
	int isEof;
	int errors;
};

FUNC_DECL_PREFIX int so_fileno(SO_FILE *stream)
{
	return stream->fd;
}

FUNC_DECL_PREFIX SO_FILE *so_fopen(const char *pathname, const char *mode)
{
	SO_FILE *file = malloc(sizeof(SO_FILE));

	// update flags and info based on mode
	int oflags;

	if (!strcmp(mode, "r")) {
		oflags = O_RDONLY;
		file->canRead = TRUE;
		file->canWrite = FALSE;
	} else if (!strcmp(mode, "w")) {
		oflags = O_WRONLY | O_CREAT | O_TRUNC;
		file->canRead = FALSE;
		file->canWrite = TRUE;
	} else if (!strcmp(mode, "a")) {
		oflags = O_WRONLY | O_CREAT | O_APPEND;
		file->canRead = FALSE;
		file->canWrite = TRUE;
	} else if (!strcmp(mode, "r+")) {
		oflags = O_RDWR;
		file->canRead = TRUE;
		file->canWrite = TRUE;
	} else if (!strcmp(mode, "w+")) {
		oflags = O_RDWR | O_CREAT | O_TRUNC;
		file->canRead = TRUE;
		file->canWrite = TRUE;
	} else if (!strcmp(mode, "a+")) {
		oflags = O_RDWR | O_CREAT | O_APPEND;
		file->canRead = TRUE;
		file->canWrite = TRUE;
	} else {
		// invalid mode
		free(file);
		return NULL;
	}

	file->fd = open(pathname, oflags, 0644);
	if (file->fd < 0) {
		free(file);
		return NULL;
	}

	file->bufCursor = 0; // will be updated in fgetc/fwritec
	file->bufCurrentSize = 0;
	file->fileOffset = 0;
	file->isEof = FALSE;
	file->errors = 0;
	file->lastOpType = OPTYPE_NOP;
	return file;
}

FUNC_DECL_PREFIX int so_fclose(SO_FILE *stream)
{
	int ret1 = 0;

	if (stream->canWrite && stream->lastOpType == OPTYPE_WRITE &&
	    stream->bufCursor > 0) {
		ret1 = so_fflush(stream);
	}

	int ret2 = close(stream->fd);

	free(stream);
	return ret1 == 0 && ret2 == 0 ? 0 : -1;
}

FUNC_DECL_PREFIX int so_fflush(SO_FILE *stream)
{
	int ret = write(stream->fd, stream->buf, stream->bufCursor);

	stream->bufCursor = 0;

	if (ret < 0) {
		stream->errors++;
		stream->lastOpType = OPTYPE_NOP;
		return SO_EOF;
	}

	stream->lastOpType = OPTYPE_NOP;
	return 0;
}

FUNC_DECL_PREFIX int so_fseek(SO_FILE *stream, long offset, int whence)
{
	int lastOpType = stream->lastOpType;

	if (lastOpType == OPTYPE_READ)
		stream->bufCursor = BUFSIZE; // invalidate buffer
	else if (lastOpType == OPTYPE_WRITE)
		so_fflush(stream);

	int fileOffset = lseek(stream->fd, offset, whence);

	if (fileOffset < 0) {
		stream->errors++;
		stream->lastOpType = OPTYPE_NOP;
		return -1;
	}

	stream->fileOffset = fileOffset;
	stream->lastOpType = OPTYPE_NOP;
	return 0;
}

FUNC_DECL_PREFIX long so_ftell(SO_FILE *stream)
{
	return stream->fileOffset;
}

FUNC_DECL_PREFIX
size_t so_fread(void *ptr, size_t size, size_t nmemb, SO_FILE *stream)
{
	if (!stream->canRead)
		return SO_EOF;

	int k = 0, i, j;

	char *membuf = malloc(size + 1);

	for (i = 0; i < nmemb; ++i) {
		memset(membuf, '\0', size + 1);

		int hitEOF = FALSE;

		for (j = 0; j < size; ++j) {
			int c = so_fgetc(stream);

			membuf[j] = c;

			// error/EOF case
			if (c == SO_EOF) {
				hitEOF = TRUE;
				break;
			}
		}

		// copy member to buffer
		memcpy(ptr + k, membuf, j);
		k += j;

		// EOF was encountered
		if (hitEOF) {
			i = 0;
			break;
		}
	}

	free(membuf);

	stream->fileOffset += k; // update file offset with read bytes

	stream->lastOpType = OPTYPE_READ;
	return i;
}

FUNC_DECL_PREFIX
size_t so_fwrite(const void *ptr, size_t size, size_t nmemb, SO_FILE *stream)
{
	if (!stream->canWrite)
		return SO_EOF;

	int i, ret, i_ret = -1;

	for (i = 0; i < nmemb * size; ++i) {
		ret = so_fputc(((unsigned char *)ptr)[i], stream);

		if (ret == SO_EOF) {
			i_ret = 0;
			break;
		}
	}

	stream->fileOffset += i; // update file offset with written bytes

	if (i_ret == -1)
		i_ret = i;

	stream->lastOpType = OPTYPE_WRITE;
	return i_ret / size;
}

FUNC_DECL_PREFIX int so_fgetc(SO_FILE *stream)
{
	if (!stream->canRead)
		return SO_EOF;

	if (stream->lastOpType == OPTYPE_NOP)
		stream->bufCursor = BUFSIZE;

	if (stream->bufCursor == BUFSIZE) {
		int ret = read(stream->fd, stream->buf, BUFSIZE);

		if (ret < 0) {
			stream->errors++;
			return SO_EOF;
		} else if (ret == 0) {
			stream->isEof = TRUE;
			return SO_EOF;
		}

		stream->bufCurrentSize = ret;
		stream->bufCursor = 0;
	}

	stream->lastOpType = OPTYPE_READ;

	// check if reached end of file
	if (stream->bufCursor >= stream->bufCurrentSize) {
		stream->isEof = TRUE;
		return SO_EOF;
	}

	return (int)stream->buf[stream->bufCursor++];
}

FUNC_DECL_PREFIX int so_fputc(int c, SO_FILE *stream)
{
	if (!stream->canWrite)
		return SO_EOF;

	if (stream->lastOpType == OPTYPE_NOP) {
		stream->bufCursor = 0;
		stream->bufCurrentSize = 0;
	}

	stream->buf[stream->bufCursor++] = c;

	int ret = 0;

	if (stream->bufCursor == BUFSIZE)
		ret = so_fflush(stream);

	stream->lastOpType = OPTYPE_WRITE;
	return ret < 0 ? SO_EOF : c;
}

FUNC_DECL_PREFIX int so_feof(SO_FILE *stream)
{
	return stream->isEof;
}

FUNC_DECL_PREFIX int so_ferror(SO_FILE *stream)
{
	return stream->errors;
}

FUNC_DECL_PREFIX SO_FILE *so_popen(const char *command, const char *type)
{
	return NULL;
}

FUNC_DECL_PREFIX int so_pclose(SO_FILE *stream)
{
	return -1;
}
