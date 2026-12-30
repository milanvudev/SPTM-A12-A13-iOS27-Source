#include "csadhoc.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

// On SPTM/TXM devices a binary that is trusted through a trust cache must have
// either a team identifier or CS_ADHOC in its CodeDirectory flags. Neither is
// refused at exec (AMFI: "has no CMS blob? Unrecoverable CT signature issue").
// ldid without -Cadhoc writes flags = 0; Sileo 2.5.1's main binary is signed
// that way and could not start on iOS 27.2. dyldhook already repairs this in
// memory for libraries (lv_bypass.c); the kernel loads a main executable's
// signature straight from the file, so there the file itself has to be right.
//
// Layout (all code signing fields big-endian, Mach-O fields little-endian):
//   mach_header_64 { magic, cputype, cpusubtype, filetype @ +12, ncmds @ +16, sizeofcmds @ +20 }
//   LC_CODE_SIGNATURE { cmd 0x1d, cmdsize, dataoff @ +8, datasize @ +12 }
//   CS_SuperBlob { magic 0xfade0cc0, length, count, index[count] { type, offset } }
//   index type 0 and 0x1000..0x1004: CS_CodeDirectory { magic 0xfade0c02, length,
//       version @ +8, flags @ +12, ..., teamOffset @ +48 when version >= 0x20200 }
//   index type 0x10000: CMS wrapper; length 8 means empty, which is what ad-hoc is
// The only bytes ever written are the 4-byte flags word of each CodeDirectory.

#define FAT_MAGIC_BE      0xcafebabeU
#define FAT_MAGIC_64_BE   0xcafebabfU
#define MH_MAGIC_64_LE    0xfeedfacfU
#define MH_EXECUTE_TYPE   2U
#define LC_CODE_SIGNATURE_CMD 0x1dU
#define CSMAGIC_SUPERBLOB 0xfade0cc0U
#define CSMAGIC_CODEDIR   0xfade0c02U
#define CSSLOT_SIGNATURE  0x10000U
#define CS_ADHOC_FLAG     0x2U

#define MAX_LOAD_COMMANDS_SIZE (1U << 20)
#define MAX_SIGNATURE_SIZE     (64U << 20)

static uint32_t rd_be32(const uint8_t *p) { return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3]; }
static uint64_t rd_be64(const uint8_t *p) { return ((uint64_t)rd_be32(p) << 32) | rd_be32(p + 4); }
static uint32_t rd_le32(const uint8_t *p) { return ((uint32_t)p[3] << 24) | ((uint32_t)p[2] << 16) | ((uint32_t)p[1] << 8) | p[0]; }

static int read_exact(int fd, void *buf, size_t size, uint64_t offset)
{
	size_t got = 0;
	while (got < size) {
		ssize_t n = pread(fd, (uint8_t *)buf + got, size - got, (off_t)(offset + got));
		if (n <= 0) return -1;
		got += (size_t)n;
	}
	return 0;
}

static int fix_slice(int fd, uint64_t sliceOff, uint64_t sliceSize)
{
	uint8_t header[32];
	if (sliceSize < sizeof(header) || read_exact(fd, header, sizeof(header), sliceOff) != 0) return -1;
	if (rd_le32(header) != MH_MAGIC_64_LE) return 0;
	if (rd_le32(header + 12) != MH_EXECUTE_TYPE) return 0;

	uint32_t ncmds = rd_le32(header + 16), sizeofcmds = rd_le32(header + 20);
	if (sizeofcmds > MAX_LOAD_COMMANDS_SIZE || (uint64_t)sizeofcmds + sizeof(header) > sliceSize) return -1;
	uint8_t *cmds = malloc(sizeofcmds ? sizeofcmds : 1);
	if (!cmds) return -1;
	uint32_t sigOff = 0, sigSize = 0;
	int result = 0;
	if (read_exact(fd, cmds, sizeofcmds, sliceOff + sizeof(header)) != 0) result = -1;
	for (uint32_t i = 0, used = 0; result == 0 && i < ncmds; i++) {
		if (used + 8 > sizeofcmds) { result = -1; break; }
		uint32_t cmd = rd_le32(cmds + used), cmdsize = rd_le32(cmds + used + 4);
		if (cmdsize < 8 || cmdsize > sizeofcmds - used) { result = -1; break; }
		if (cmd == LC_CODE_SIGNATURE_CMD && cmdsize >= 16) {
			sigOff = rd_le32(cmds + used + 8);
			sigSize = rd_le32(cmds + used + 12);
		}
		used += cmdsize;
	}
	free(cmds);
	if (result != 0 || !sigOff) return result;
	if (sigOff > sliceSize || sigSize > sliceSize - sigOff || sigSize < 12 || sigSize > MAX_SIGNATURE_SIZE) return -1;

	uint8_t *sb = malloc(sigSize);
	if (!sb) return -1;
	if (read_exact(fd, sb, sigSize, sliceOff + sigOff) != 0) { free(sb); return -1; }

	uint32_t sbLen = 0, count = 0;
	if (rd_be32(sb) != CSMAGIC_SUPERBLOB) goto done;
	sbLen = rd_be32(sb + 4);
	count = rd_be32(sb + 8);
	if (sbLen > sigSize || (uint64_t)count * 8 + 12 > sbLen) { result = -1; goto done; }

	// Anything with a real CMS signature or a team identifier is left alone
	for (uint32_t i = 0; i < count; i++) {
		uint32_t type = rd_be32(sb + 12 + i * 8), off = rd_be32(sb + 16 + i * 8);
		if (type == CSSLOT_SIGNATURE) {
			if (off > sbLen || sbLen - off < 8) { result = -1; goto done; }
			if (rd_be32(sb + off + 4) > 8) goto done;
		}
		else if (type == 0 || (type >= 0x1000 && type <= 0x1004)) {
			if (off > sbLen || sbLen - off < 52) { result = -1; goto done; }
			if (rd_be32(sb + off) != CSMAGIC_CODEDIR) continue;
			if (rd_be32(sb + off + 8) >= 0x20200 && rd_be32(sb + off + 48) != 0) goto done;
		}
	}

	for (uint32_t i = 0; i < count; i++) {
		uint32_t type = rd_be32(sb + 12 + i * 8), off = rd_be32(sb + 16 + i * 8);
		if (type != 0 && (type < 0x1000 || type > 0x1004)) continue;
		if (rd_be32(sb + off) != CSMAGIC_CODEDIR) continue;
		uint32_t flags = rd_be32(sb + off + 12);
		if (flags & CS_ADHOC_FLAG) continue;
		flags |= CS_ADHOC_FLAG;
		uint8_t word[4] = { (uint8_t)(flags >> 24), (uint8_t)(flags >> 16), (uint8_t)(flags >> 8), (uint8_t)flags };
		if (pwrite(fd, word, sizeof(word), (off_t)(sliceOff + sigOff + off + 12)) != (ssize_t)sizeof(word)) { result = -1; goto done; }
		result = 1;
	}

done:
	free(sb);
	return result;
}

int csadhoc_fix_executable(const char *path)
{
	// Read-only first: almost every file needs no change, and then it is never opened for writing
	for (int pass = 0; pass < 2; pass++) {
		int fd = open(path, pass == 0 ? O_RDONLY : O_RDWR);
		if (fd < 0) return -1;
		struct stat st;
		if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < 32) { close(fd); return pass == 0 ? 0 : -1; }

		int result = 0;
		uint8_t magic[8];
		if (read_exact(fd, magic, sizeof(magic), 0) != 0) { close(fd); return -1; }
		uint32_t m = rd_be32(magic);
		if (m == FAT_MAGIC_BE || m == FAT_MAGIC_64_BE) {
			uint32_t narch = rd_be32(magic + 4);
			size_t entry = (m == FAT_MAGIC_BE) ? 20 : 32;
			if (narch > 16) { close(fd); return -1; }
			for (uint32_t i = 0; result >= 0 && i < narch; i++) {
				uint8_t e[32];
				if (read_exact(fd, e, entry, 8 + (uint64_t)i * entry) != 0) { result = -1; break; }
				uint64_t off = (m == FAT_MAGIC_BE) ? rd_be32(e + 8) : rd_be64(e + 8);
				uint64_t len = (m == FAT_MAGIC_BE) ? rd_be32(e + 12) : rd_be64(e + 16);
				if (off > (uint64_t)st.st_size || len > (uint64_t)st.st_size - off) { result = -1; break; }
				int r = fix_slice(fd, off, len);
				if (r < 0) result = -1; else if (r > 0) result = 1;
			}
		}
		else {
			result = fix_slice(fd, 0, (uint64_t)st.st_size);
		}

		if (pass == 1 && result == 1) fsync(fd);
		close(fd);
		// pass 0 opened read-only, so a needed change shows up as a failed pwrite (-1)
		if (pass == 0 && result == 0) return 0;
		if (pass == 1) return result;
	}
	return -1;
}
