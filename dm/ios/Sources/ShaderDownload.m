// Shader library download for the setup screen: fetch nxnative-shaders.7z from the "shaders" release of the repository the app was built from (DmRepo.h), unpack its msl/ folder (the README beside it is dropped) and move
// that folder to Documents/msl, replacing the one there. main.m (msl_locate) then decides whether the set is the right one for this build.
// The release's zip is written with `zip -0` (stored, .github/workflows/build.yml), but entries that are deflated are read as well. Zip64 archives are not (the asset stays under 2 GiB).
#import "ShaderDownload.h"
#import "DmRepo.h"
#import <compression.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

static NSURL *shaders_url(void) { return dm_repo_url(@"releases/download/shaders/nxnative-shaders.7z"); }   // the shaders release of the repository this app was built from (DmRepo.h), not a fixed one: a fork downloads its own release
static NSString *const kErrorDomain = @"DmShaderDownload";
static volatile int g_cancel;   // set by dm_shader_download_cancel, read by the unpacking loops

static NSError *shader_error(NSString *message) { return [NSError errorWithDomain:kErrorDomain code:1 userInfo:@{NSLocalizedDescriptionKey: message}]; }
static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static int write_all(int fd, const uint8_t *p, size_t n) {
    while (n) { ssize_t w = write(fd, p, n); if (w < 0 && errno == EINTR) continue; if (w <= 0) return 0; p += w; n -= (size_t)w; }
    return 1;
}
static int read_at(int fd, void *buf, size_t n, off_t at) {
    uint8_t *p = buf;
    while (n) { ssize_t r = pread(fd, p, n, at); if (r < 0 && errno == EINTR) continue; if (r <= 0) return 0; p += r; at += r; n -= (size_t)r; }
    return 1;
}

@interface DmZipEntry : NSObject { @public NSString *rel; BOOL dir; uint16_t method; uint64_t csize, usize, local; } @end
@implementation DmZipEntry @end

// The entries under msl/ with their path relative to msl/. Anything else (README.txt, __MACOSX) is left out; a path that could leave the folder is an error
static NSArray<DmZipEntry *> *zip_msl_entries(int fd, off_t size, NSError **err) {
    size_t tail = (size_t)MIN((off_t)(65535 + 22), size); uint8_t *buf = malloc(tail);
    if (!buf || !read_at(fd, buf, tail, size - (off_t)tail)) { free(buf); *err = shader_error(@"The downloaded file could not be read."); return nil; }
    ssize_t e = -1;
    for (ssize_t i = (ssize_t)tail - 22; i >= 0; i--) if (rd32(buf + i) == 0x06054b50) { e = i; break; }
    if (e < 0) { free(buf); *err = shader_error(@"The downloaded file is not a zip archive."); return nil; }
    uint16_t count = rd16(buf + e + 10); uint32_t cd_size = rd32(buf + e + 12), cd_off = rd32(buf + e + 16); free(buf);
    if (count == 0xFFFF || cd_size == 0xFFFFFFFFu || cd_off == 0xFFFFFFFFu || (off_t)cd_off + (off_t)cd_size > size) { *err = shader_error(@"The downloaded zip archive is not supported."); return nil; }
    uint8_t *cd = malloc(cd_size ?: 1);
    if (!cd || !read_at(fd, cd, cd_size, cd_off)) { free(cd); *err = shader_error(@"The downloaded file could not be read."); return nil; }
    NSMutableArray<DmZipEntry *> *out = [NSMutableArray array]; size_t at = 0;
    for (uint16_t i = 0; i < count; i++) {
        if (at + 46 > cd_size || rd32(cd + at) != 0x02014b50) { free(cd); *err = shader_error(@"The downloaded zip archive is damaged."); return nil; }
        uint16_t flags = rd16(cd + at + 8), method = rd16(cd + at + 10), nlen = rd16(cd + at + 28), xlen = rd16(cd + at + 30), clen = rd16(cd + at + 32);
        uint32_t csize = rd32(cd + at + 20), usize = rd32(cd + at + 24), local = rd32(cd + at + 42);
        if (at + 46 + nlen + xlen + clen > cd_size) { free(cd); *err = shader_error(@"The downloaded zip archive is damaged."); return nil; }
        NSString *name = memchr(cd + at + 46, 0, nlen) ? nil : [[NSString alloc] initWithBytes:cd + at + 46 length:nlen encoding:NSUTF8StringEncoding];
        at += 46 + nlen + xlen + clen;
        if (!name) { free(cd); *err = shader_error(@"The downloaded zip archive has an unreadable file name."); return nil; }
        if (![name hasPrefix:@"msl/"]) continue;
        NSString *rel = [name substringFromIndex:4]; BOOL dir = [rel hasSuffix:@"/"];
        if (dir) rel = [rel substringToIndex:rel.length - 1];
        if (!rel.length) continue;   // msl/ itself
        for (NSString *part in [rel componentsSeparatedByString:@"/"])
            if (!part.length || [part isEqualToString:@".."] || [part isEqualToString:@"."] || [part containsString:@"\\"]) { free(cd); *err = shader_error(@"The downloaded zip archive has an unsafe file name."); return nil; }
        if (flags & 1) { free(cd); *err = shader_error(@"The downloaded zip archive is encrypted."); return nil; }
        if (csize == 0xFFFFFFFFu || usize == 0xFFFFFFFFu || local == 0xFFFFFFFFu) { free(cd); *err = shader_error(@"The downloaded zip archive is not supported."); return nil; }
        if (method != 0 && method != 8) { free(cd); *err = shader_error(@"The downloaded zip archive uses an unsupported compression."); return nil; }
        DmZipEntry *z = [DmZipEntry new];
        z->rel = rel; z->dir = dir; z->method = method; z->csize = csize; z->usize = usize; z->local = local;
        [out addObject:z];
    }
    free(cd); return out;
}

// Writes one entry's data to dst. Stored: a copy. Deflated: raw deflate through Apple's compression library (COMPRESSION_ZLIB is the raw format a zip holds)
static NSError *zip_extract(int fd, DmZipEntry *z, NSString *dst, uint64_t *done, uint64_t total, void (^prog)(double)) {
    uint8_t lh[30];
    if (!read_at(fd, lh, sizeof lh, (off_t)z->local) || rd32(lh) != 0x04034b50) return shader_error(@"The downloaded zip archive is damaged.");
    off_t data = (off_t)z->local + 30 + rd16(lh + 26) + rd16(lh + 28);
    int out = open(dst.fileSystemRepresentation, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out < 0) return [NSError errorWithDomain:NSPOSIXErrorDomain code:errno userInfo:@{NSLocalizedDescriptionKey: [NSString stringWithFormat:@"Could not create %@ (%s).", dst.lastPathComponent, strerror(errno)]}];
    enum { CHUNK = 1 << 20 };
    uint8_t *in = malloc(CHUNK), *buf = malloc(CHUNK); NSError *err = nil; uint64_t written = 0, remaining = z->csize;
    compression_stream s; int have_stream = 0;
    if (!in || !buf) err = shader_error(@"Out of memory.");
    if (!err && z->method == 8) {
        if (compression_stream_init(&s, COMPRESSION_STREAM_DECODE, COMPRESSION_ZLIB) != COMPRESSION_STATUS_OK) err = shader_error(@"Could not start unpacking.");
        else { have_stream = 1; s.src_ptr = in; s.src_size = 0; s.dst_ptr = buf; s.dst_size = CHUNK; }
    }
    if (!err && z->method == 0) {
        if (z->csize != z->usize) err = shader_error(@"The downloaded zip archive is damaged.");
        for (off_t at = data; !err && remaining;) {
            size_t n = (size_t)MIN((uint64_t)CHUNK, remaining);
            if (g_cancel) err = [NSError errorWithDomain:NSURLErrorDomain code:NSURLErrorCancelled userInfo:nil];
            else if (!read_at(fd, in, n, at)) err = shader_error(@"The downloaded file could not be read.");
            else if (!write_all(out, in, n)) err = shader_error(@"Could not write the shader libraries (is the device full?).");
            else { at += (off_t)n; remaining -= n; written += n; *done += n; prog(total ? (double)*done / (double)total : -1); }
        }
    } else if (!err) {
        compression_status st = COMPRESSION_STATUS_OK; off_t at = data;
        do {
            if (g_cancel) { err = [NSError errorWithDomain:NSURLErrorDomain code:NSURLErrorCancelled userInfo:nil]; break; }
            if (s.src_size == 0 && remaining) {
                size_t n = (size_t)MIN((uint64_t)CHUNK, remaining);
                if (!read_at(fd, in, n, at)) { err = shader_error(@"The downloaded file could not be read."); break; }
                at += (off_t)n; remaining -= n; s.src_ptr = in; s.src_size = n;
            }
            st = compression_stream_process(&s, remaining ? 0 : COMPRESSION_STREAM_FINALIZE);
            if (st == COMPRESSION_STATUS_ERROR) { err = shader_error(@"The downloaded zip archive is damaged."); break; }
            size_t produced = CHUNK - s.dst_size;
            if (!produced && st == COMPRESSION_STATUS_OK && !s.src_size && !remaining) { err = shader_error(@"The downloaded zip archive is damaged."); break; }   // the data ended inside the stream
            if (produced) {
                if (!write_all(out, buf, produced)) { err = shader_error(@"Could not write the shader libraries (is the device full?)."); break; }
                written += produced; *done += produced; prog(total ? (double)*done / (double)total : -1);
                s.dst_ptr = buf; s.dst_size = CHUNK;
            }
        } while (st == COMPRESSION_STATUS_OK);
        if (!err && st != COMPRESSION_STATUS_END) err = shader_error(@"The downloaded zip archive is damaged.");
    }
    if (have_stream) compression_stream_destroy(&s);
    free(in); free(buf); close(out);
    if (!err && written != z->usize) err = shader_error(@"The downloaded zip archive is damaged.");
    return err;
}

// ---- 7z (LZMA): the shaders archive is a .7z, one solid folder, LZMA or stored, with a stored or LZMA header ----
// The header format follows the 7z specification: numbers are 7z's own encoding (the first byte's high bits count the
// extra bytes), the header is an optional encoded stream, then the main streams and the file names (UTF-16).
#define K7_MAX_FOLDERS 8
#define K7_MAX_STREAMS 65536
#define K7_MAX_FILES 65536
#define K7_NAME_MAX 512
#define K7_HEADER_MAX (64u << 20)

typedef struct { const uint8_t *b; size_t len, at; } r7_t;
typedef struct { uint8_t id[8]; int idlen; uint8_t props[8]; int propslen; uint64_t unpack; } f7_coder_t;
typedef struct {
    uint64_t pack_pos;
    uint64_t pack_size[K7_MAX_FOLDERS];
    int npack, nfolders;
    f7_coder_t folder[K7_MAX_FOLDERS];
    int nsub[K7_MAX_FOLDERS];
    uint64_t sub_size[K7_MAX_STREAMS];
    int nsub_total;
} si7_t;
typedef struct { uint32_t noff; uint16_t nlen; uint8_t dir; uint64_t size; } fi7_t;   // the name is nlen UTF-16 units at header + noff
typedef struct { si7_t main; fi7_t files[K7_MAX_FILES]; int nfiles, ndata; uint64_t total; uint8_t *header; } h7_t;

static int r7_read(r7_t *r, void *out, size_t n) { if (r->at + n > r->len) return 0; memcpy(out, r->b + r->at, n); r->at += n; return 1; }
static int r7_byte(r7_t *r, uint8_t *v) { return r7_read(r, v, 1); }
static int r7_skip(r7_t *r, size_t n) { if (r->at + n > r->len) return 0; r->at += n; return 1; }

static int r7_num(r7_t *r, uint64_t *v) {   // 7z's ReadNumber, not LEB128
    uint8_t first;
    if (!r7_byte(r, &first)) return 0;
    uint64_t value = 0;
    uint8_t mask = 0x80;
    for (int i = 0; i < 8; i++) {
        if (!(first & mask)) { value += (uint64_t)(first & (mask - 1)) << (i * 8); *v = value; return 1; }
        uint8_t b;
        if (!r7_byte(r, &b)) return 0;
        value |= (uint64_t)b << (8 * i);
        mask >>= 1;
    }
    *v = value;
    return 1;
}

static int r7_bits(r7_t *r, uint8_t *out, size_t n) {   // n bits, most significant first, as 0/1
    uint8_t cur = 0, mask = 0;
    for (size_t i = 0; i < n; i++) {
        if (!mask) { if (!r7_byte(r, &cur)) return 0; mask = 0x80; }
        out[i] = (cur & mask) ? 1 : 0;
        mask >>= 1;
    }
    return 1;
}

static int r7_digests(r7_t *r, size_t n) {
    uint8_t all_defined;
    if (!r7_byte(r, &all_defined)) return 0;
    if (all_defined) return r7_skip(r, 4 * n);
    uint8_t *def = malloc(n ? n : 1);
    if (!def) return 0;
    int ok = r7_bits(r, def, n);
    size_t k = 0;
    for (size_t i = 0; ok && i < n; i++) k += def[i];
    free(def);
    return ok && r7_skip(r, 4 * k);
}

static int r7_streams(r7_t *r, si7_t *s) {
    memset(s, 0, sizeof *s);
    int have_folders = 0;
    while (1) {
        uint8_t sid;
        if (!r7_byte(r, &sid)) return 0;
        if (sid == 0x00) break;
        if (sid == 0x06) {   // kPackInfo
            uint64_t n;
            if (!r7_num(r, &s->pack_pos) || !r7_num(r, &n) || n > K7_MAX_FOLDERS) return 0;
            s->npack = (int)n;
            while (1) {
                uint8_t q;
                if (!r7_byte(r, &q)) return 0;
                if (q == 0x00) break;
                if (q == 0x09) { for (int i = 0; i < s->npack; i++) if (!r7_num(r, &s->pack_size[i])) return 0; }
                else if (q == 0x0a) { if (!r7_digests(r, (size_t)s->npack)) return 0; }
                else return 0;
            }
        } else if (sid == 0x07) {   // kUnpackInfo
            uint8_t q;
            uint64_t nf;
            if (!r7_byte(r, &q) || q != 0x0b || !r7_num(r, &nf) || nf > K7_MAX_FOLDERS) return 0;
            s->nfolders = (int)nf;
            if (!r7_byte(r, &q) || q != 0) return 0;   // external folder data is not supported
            for (int f = 0; f < s->nfolders; f++) {
                uint64_t ncod;
                if (!r7_num(r, &ncod) || ncod != 1) return 0;   // one coder per folder
                uint8_t flags;
                if (!r7_byte(r, &flags)) return 0;
                f7_coder_t *c = &s->folder[f];
                c->idlen = flags & 0x0f;
                if (c->idlen > 8 || !r7_read(r, c->id, (size_t)c->idlen)) return 0;
                uint64_t nin = 1, nout = 1;
                if (flags & 0x10) { if (!r7_num(r, &nin) || !r7_num(r, &nout)) return 0; }
                if (nin != 1 || nout != 1) return 0;
                if (flags & 0x20) {
                    uint64_t ps;
                    if (!r7_num(r, &ps) || ps > sizeof c->props) return 0;
                    c->propslen = (int)ps;
                    if (!r7_read(r, c->props, (size_t)ps)) return 0;
                }
            }
            if (!r7_byte(r, &q) || q != 0x0c) return 0;   // kCodersUnpackSize
            for (int f = 0; f < s->nfolders; f++) if (!r7_num(r, &s->folder[f].unpack)) return 0;
            if (!r7_byte(r, &q)) return 0;
            if (q == 0x0a) { if (!r7_digests(r, (size_t)s->nfolders) || !r7_byte(r, &q)) return 0; }
            if (q != 0x00) return 0;
            have_folders = 1;
        } else if (sid == 0x08) {   // kSubStreamsInfo
            if (!have_folders) return 0;
            int num[K7_MAX_FOLDERS], have_sizes = 0, nst = 0;
            for (int f = 0; f < s->nfolders; f++) num[f] = 1;
            while (1) {
                uint8_t q;
                if (!r7_byte(r, &q)) return 0;
                if (q == 0x00) break;
                if (q == 0x0d) {
                    for (int f = 0; f < s->nfolders; f++) {
                        uint64_t v;
                        if (!r7_num(r, &v) || v > K7_MAX_STREAMS) return 0;
                        num[f] = (int)v;
                    }
                } else if (q == 0x09) {
                    have_sizes = 1;
                    nst = 0;
                    for (int f = 0; f < s->nfolders; f++) {
                        if (num[f] == 0) continue;
                        uint64_t acc = 0;
                        for (int k = 0; k < num[f] - 1; k++) {
                            uint64_t v;
                            if (!r7_num(r, &v) || nst >= K7_MAX_STREAMS) return 0;
                            s->sub_size[nst++] = v;
                            acc += v;
                        }
                        if (nst >= K7_MAX_STREAMS) return 0;
                        s->sub_size[nst++] = s->folder[f].unpack - acc;
                    }
                } else if (q == 0x0a) {
                    int total = 0;
                    for (int f = 0; f < s->nfolders; f++) total += num[f];
                    if (!r7_digests(r, (size_t)total)) return 0;
                } else return 0;
            }
            if (!have_sizes) {
                nst = 0;
                for (int f = 0; f < s->nfolders; f++) if (num[f] > 0 && nst < K7_MAX_STREAMS) s->sub_size[nst++] = s->folder[f].unpack;
            }
            for (int f = 0; f < s->nfolders; f++) s->nsub[f] = num[f];
            s->nsub_total = nst;
        } else return 0;
    }
    return have_folders;
}

typedef struct { int fd; uint64_t size; } h7_ctx_t;
// Decodes one folder stream (LZMA1 or stored) to memory: the header stream, which is small. NULL if it cannot.
static uint8_t *h7_decode(void *ctx, uint64_t pack_pos, uint64_t pack_size, const uint8_t *props, int props_len, uint64_t unpack, uint64_t *out_len);

// sig is the archive's first 32 bytes; the next header is read from ctx's file at 0x20 + its offset.
static int h7_parse(h7_ctx_t *ctx, const uint8_t sig[32], h7_t *h) {
    if (memcmp(sig, "7z\xbc\xaf\x27\x1c", 6)) return 0;
    uint64_t nh_off, nh_size;
    memcpy(&nh_off, sig + 12, 8);
    memcpy(&nh_size, sig + 20, 8);
    if (nh_off > ctx->size || nh_size > ctx->size || 0x20 + nh_off + nh_size > ctx->size) return 0;
    uint8_t *next = malloc((size_t)nh_size ?: 1);
    if (!next) return 0;
    if (!read_at(ctx->fd, next, (size_t)nh_size, (off_t)(0x20 + nh_off))) { free(next); return 0; }
    r7_t r = { next, (size_t)nh_size, 0 };
    uint8_t *decoded = NULL;
    uint8_t pid;
    int result = 0;
    if (!r7_byte(&r, &pid)) goto out;
    if (pid == 0x17) {   // kEncodedHeader
        si7_t hs;
        if (!r7_streams(&r, &hs) || hs.nfolders != 1) goto out;
        f7_coder_t *c = &hs.folder[0];
        uint64_t decoded_len = 0;
        decoded = h7_decode(ctx, hs.pack_pos, hs.pack_size[0], c->props, c->propslen, c->unpack, &decoded_len);
        if (!decoded) goto out;
        r = (r7_t){ decoded, (size_t)decoded_len, 0 };
        if (!r7_byte(&r, &pid)) goto out;
    }
    if (pid != 0x01) goto out;
    memset(h, 0, sizeof *h);
    {
        int have_main = 0;
        while (1) {
            uint8_t q;
            if (!r7_byte(&r, &q)) break;
            if (q == 0x00) { result = have_main && h->nfiles > 0; break; }
            if (q == 0x02) {   // kArchiveProperties
                while (1) {
                    uint8_t a;
                    uint64_t sz;
                    if (!r7_byte(&r, &a) || a == 0x00) break;
                    if (!r7_num(&r, &sz) || !r7_skip(&r, (size_t)sz)) break;
                }
            } else if (q == 0x04) {
                if (!r7_streams(&r, &h->main)) break;
                have_main = 1;
            } else if (q == 0x05) {   // kFilesInfo
                uint64_t nf;
                if (!r7_num(&r, &nf) || nf > K7_MAX_FILES) break;
                h->nfiles = (int)nf;
                uint8_t *empty = calloc((size_t)h->nfiles, 1);
                int have_empty = 0, names = 0;
                if (!empty) break;
                while (1) {
                    uint8_t a;
                    uint64_t sz;
                    if (!r7_byte(&r, &a) || a == 0x00) break;
                    if (!r7_num(&r, &sz) || r.at + sz > r.len) { names = -1; break; }
                    size_t end = r.at + (size_t)sz;
                    if (a == 0x0e) { if (!r7_bits(&r, empty, (size_t)h->nfiles)) { names = -1; break; } have_empty = 1; }
                    else if (a == 0x0f) { uint8_t tmp[K7_MAX_FILES]; if (!r7_bits(&r, tmp, (size_t)h->nfiles)) { names = -1; break; } }
                    else if (a == 0x11) {
                        uint8_t ext;
                        if (!r7_byte(&r, &ext) || ext) { names = -1; break; }
                        int idx = 0;
                        while (r.at + 1 < end && idx < h->nfiles) {
                            size_t start = r.at, j = r.at;
                            while (j + 1 < end && !(r.b[j] == 0 && r.b[j + 1] == 0)) j += 2;
                            size_t units = (j - start) / 2;
                            h->files[idx].noff = (uint32_t)start;   // into the header buffer, kept in h->header
                            h->files[idx].nlen = units > 0xfffe ? 0xfffe : (uint16_t)units;
                            idx++;
                            r.at = j + 2;
                        }
                        names = idx;
                    }
                    r.at = end;
                }
                if (names > 0) {
                    int st = 0;
                    for (int i = 0; i < h->nfiles; i++) {
                        h->files[i].dir = have_empty && empty[i];
                        if (h->files[i].dir) continue;
                        if (st >= h->main.nsub_total) break;
                        h->files[i].size = h->main.sub_size[st++];
                        h->total += h->files[i].size;
                        h->ndata++;
                    }
                    result = st == h->main.nsub_total && have_main && h->ndata > 0;
                }
                free(empty);
                break;
            } else break;
        }
    }
out:
    if (result) {
        h->header = decoded ? decoded : next;   // the file names point into it
        if (decoded) free(next);
    } else {
        free(decoded);
        free(next);
    }
    return result;
}

// The 7z stream of one folder, decoded from fd at at: LZMA1 through Apple's compression library, whose LZMA decoder
// takes the .lzma "alone" framing (5 property bytes and the uncompressed size), or a stored stream. sink gets the
// output in order; it is never told the stream ended (7z omits LZMA's end marker), only that the size was reached.
typedef int (*h7_sink_t)(void *ctx, const uint8_t *p, size_t n);
static NSError *h7_stream(int fd, uint64_t at, uint64_t packed, const uint8_t *props, int props_len, uint64_t unpack, h7_sink_t sink, void *ctx) {
    if (!props_len) {   // stored (the copy coder)
        enum { CHUNK = 1 << 20 };
        uint8_t *buf = malloc(CHUNK);
        if (!buf) return shader_error(@"Out of memory.");
        NSError *err = nil;
        for (uint64_t done = 0; done < unpack && !err;) {
            size_t n = (size_t)MIN((uint64_t)CHUNK, unpack - done);
            if (!read_at(fd, buf, n, (off_t)(at + done))) err = shader_error(@"The downloaded file could not be read.");
            else if (!sink(ctx, buf, n)) err = shader_error(@"Could not write the shader libraries (is the device full?).");
            done += n;
        }
        free(buf);
        return err;
    }
    if (props_len != 5) return shader_error(@"The shaders archive uses an unsupported LZMA coder.");
    uint8_t hdr[13];
    memcpy(hdr, props, 5);
    for (int i = 0; i < 8; i++) hdr[5 + i] = (uint8_t)(unpack >> (8 * i));
    compression_stream s;
    if (compression_stream_init(&s, COMPRESSION_STREAM_DECODE, COMPRESSION_LZMA) != COMPRESSION_STATUS_OK) return shader_error(@"Could not start unpacking.");
    enum { CHUNK = 1 << 20 };
    uint8_t *in = malloc(CHUNK), *out = malloc(CHUNK);
    NSError *err = nil;
    if (!in || !out) err = shader_error(@"Out of memory.");
    s.src_ptr = hdr; s.src_size = sizeof hdr;
    int header_left = 1, stall = 0;
    uint64_t fed = 0, done = 0;
    while (!err) {
        if (s.src_size == 0) {
            if (header_left) header_left = 0;
            else if (fed < packed) {
                size_t n = (size_t)MIN((uint64_t)CHUNK, packed - fed);
                if (!read_at(fd, in, n, (off_t)(at + fed))) { err = shader_error(@"The downloaded file could not be read."); break; }
                fed += n;
                s.src_ptr = in;
                s.src_size = n;
            }
        }
        size_t src_before = s.src_size;
        s.dst_ptr = out;
        s.dst_size = CHUNK;
        compression_status st = compression_stream_process(&s, 0);   // never FINALIZE: the stream has no end marker
        if (st == COMPRESSION_STATUS_ERROR) { err = shader_error(@"The downloaded archive is damaged."); break; }
        size_t produced = CHUNK - s.dst_size;
        if (produced) {
            if (done + produced > unpack) { err = shader_error(@"The downloaded archive is damaged."); break; }
            if (!sink(ctx, out, produced)) { err = shader_error(@"Could not write the shader libraries (is the device full?)."); break; }
            done += produced;
        }
        if (produced == 0 && s.src_size == src_before) {   // no input taken, no output: the stream is stuck or over
            if (++stall > 4 || (fed == packed && src_before == 0)) { err = shader_error(@"The downloaded archive is damaged."); break; }
        } else stall = 0;
        if (done == unpack) break;
        if (st == COMPRESSION_STATUS_END) { err = shader_error(@"The downloaded archive is damaged."); break; }
    }
    compression_stream_destroy(&s);
    free(in);
    free(out);
    return err;
}

typedef struct { uint8_t *buf; size_t len, cap; } membuf_t;
static int membuf_sink(void *ctx, const uint8_t *p, size_t n) {
    membuf_t *m = ctx;
    if (m->len + n > m->cap) {
        size_t cap = (m->len + n) * 2;
        uint8_t *b = realloc(m->buf, cap);
        if (!b) return 0;
        m->buf = b;
        m->cap = cap;
    }
    memcpy(m->buf + m->len, p, n);
    m->len += n;
    return 1;
}

static uint8_t *h7_decode(void *ctx, uint64_t pack_pos, uint64_t pack_size, const uint8_t *props, int props_len, uint64_t unpack, uint64_t *out_len) {
    h7_ctx_t *c = ctx;
    if (unpack == 0 || unpack > K7_HEADER_MAX) return NULL;
    membuf_t m = { 0 };
    NSError *err = h7_stream(c->fd, 0x20 + pack_pos, pack_size, props, props_len, unpack, membuf_sink, &m);
    if (err || m.len != unpack) { free(m.buf); if (err) fprintf(stderr, "[RED] boot: 7z header: %s\n", err.localizedDescription.UTF8String); return NULL; }
    *out_len = m.len;
    return m.buf;
}

typedef struct {
    int fd;
    NSString *stage;
    h7_t *h;
    int idx;
    uint64_t left, done;
    void (^prog)(double);
} filesink_t;

// Opens the next file with data: a skipped one (README.txt and the like) gets fd -1 and its bytes are discarded
static int filesink_next(filesink_t *f) {
    while (f->idx < f->h->nfiles) {
        fi7_t *e = &f->h->files[f->idx++];
        if (e->dir) continue;
        f->left = e->size;
        f->fd = -1;
        char nm[K7_NAME_MAX];
        size_t k = 0;
        int ascii = 1;
        for (int u = 0; u < e->nlen && k + 1 < sizeof nm; u++) {
            uint16_t ch;
            memcpy(&ch, f->h->header + e->noff + 2 * (size_t)u, 2);
            if (ch >= 0x80) { ascii = 0; break; }
            nm[k++] = (char)ch;
        }
        nm[k] = 0;
        if (ascii && k > 4 && !strncmp(nm, "msl/", 4)) {
            NSString *rel = [NSString stringWithUTF8String:nm + 4];
            NSString *dst = [f->stage stringByAppendingPathComponent:rel];
            [[NSFileManager defaultManager] createDirectoryAtPath:dst.stringByDeletingLastPathComponent withIntermediateDirectories:YES attributes:nil error:nil];
            f->fd = open(dst.fileSystemRepresentation, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (f->fd < 0) return 0;
        }
        return 1;
    }
    return 0;
}

static int filesink_write(void *ctx, const uint8_t *p, size_t n) {
    filesink_t *f = ctx;
    while (n) {
        if (f->left == 0) {
            if (f->fd >= 0) { close(f->fd); f->fd = -1; }
            if (!filesink_next(f)) return 0;
            continue;
        }
        size_t take = n < f->left ? n : (size_t)f->left;
        if (f->fd >= 0 && !write_all(f->fd, p, take)) return 0;
        f->left -= take;
        f->done += take;
        p += take;
        n -= take;
        if (f->prog && f->h->total) f->prog((double)f->done / (double)f->h->total);
    }
    return 1;
}

// .7z -> Documents/msl: the same staging and swap as the zip path.
static NSError *install_msl(NSString *doc);
static NSError *unpack_msl_7z(NSString *archive, NSString *doc, void (^progress)(double)) {
    NSFileManager *fm = NSFileManager.defaultManager;
    int fd = open(archive.fileSystemRepresentation, O_RDONLY);
    if (fd < 0) return shader_error(@"The downloaded file could not be opened.");
    struct stat st;
    if (fstat(fd, &st) || st.st_size < 32) { close(fd); return shader_error(@"The downloaded file is not a 7z archive."); }
    uint8_t sig[32];
    if (!read_at(fd, sig, sizeof sig, 0)) { close(fd); return shader_error(@"The downloaded file could not be read."); }
    h7_t *h = calloc(1, sizeof *h);
    if (!h) { close(fd); return shader_error(@"Out of memory."); }
    h7_ctx_t ctx = { fd, (uint64_t)st.st_size };
    NSError *err = nil;
    if (!h7_parse(&ctx, sig, h) || h->main.nfolders < 1) err = shader_error(@"The downloaded 7z archive is damaged or not supported.");
    NSString *stage = [doc stringByAppendingPathComponent:@"msl.download"];
    if (!err) [fm removeItemAtPath:stage error:nil];
    if (!err && ![fm createDirectoryAtPath:stage withIntermediateDirectories:YES attributes:nil error:&err] && !err)
        err = shader_error(@"Could not create the shader folder.");
    if (!err) {
        filesink_t sink = { -1, stage, h, 0, 0, 0, progress };
        if (!filesink_next(&sink)) err = shader_error(@"Could not create the shader libraries.");
        if (!err) {
            f7_coder_t *c = &h->main.folder[0];
            err = h7_stream(fd, 0x20 + h->main.pack_pos, h->main.pack_size[0], c->props, c->propslen, c->unpack, filesink_write, &sink);
        }
        if (sink.fd >= 0) close(sink.fd);
        if (!err && sink.done != h->total) err = shader_error(@"The downloaded 7z archive is damaged.");
    }
    free(h);
    close(fd);
    if (!err && ![fm fileExistsAtPath:[stage stringByAppendingPathComponent:@"msl.id"]]) err = shader_error(@"The downloaded shader libraries have no msl.id.");
    if (err) { [fm removeItemAtPath:stage error:nil]; return err; }
    return install_msl(doc);
}


// The staged msl.download swapped into Documents/msl (the old one dropped): shared by both archive formats.
static NSError *install_msl(NSString *doc) {
    NSFileManager *fm = NSFileManager.defaultManager;
    NSString *stage = [doc stringByAppendingPathComponent:@"msl.download"], *msl = [doc stringByAppendingPathComponent:@"msl"];
    NSError *err = nil;
    NSString *old = nil;
    if ([fm fileExistsAtPath:msl]) {
        old = [doc stringByAppendingPathComponent:[@"msl.old-" stringByAppendingString:NSUUID.UUID.UUIDString]];
        if (![fm moveItemAtPath:msl toPath:old error:&err]) { [fm removeItemAtPath:stage error:nil]; return err; }
    }
    if (![fm moveItemAtPath:stage toPath:msl error:&err]) { if (old) [fm moveItemAtPath:old toPath:msl error:nil]; [fm removeItemAtPath:stage error:nil]; return err; }
    if (old) [fm removeItemAtPath:old error:nil];
    [[NSURL fileURLWithPath:msl] setResourceValue:@YES forKey:NSURLIsExcludedFromBackupKey error:nil];   // like the other game files (main.m)
    return nil;
}

// zip or 7z -> Documents/msl: unpacked beside it first (Documents/msl.download), then swapped in, so a failed or
// cancelled download leaves the msl folder that was there
static NSError *unpack_msl(NSString *zip, NSString *doc, void (^progress)(double)) {
    int fd0 = open(zip.fileSystemRepresentation, O_RDONLY);
    if (fd0 < 0) return shader_error(@"The downloaded file could not be opened.");
    uint8_t magic[6];
    int got = read_at(fd0, magic, sizeof magic, 0);
    close(fd0);
    if (!got) return shader_error(@"The downloaded file could not be read.");
    if (memcmp(magic, "7z\xbc\xaf\x27\x1c", 6) == 0) return unpack_msl_7z(zip, doc, progress);
    NSFileManager *fm = NSFileManager.defaultManager;
    int fd = open(zip.fileSystemRepresentation, O_RDONLY); if (fd < 0) return shader_error(@"The downloaded file could not be opened.");
    struct stat st; if (fstat(fd, &st) || st.st_size < 22) { close(fd); return shader_error(@"The downloaded file is not a zip archive."); }
    NSError *err = nil;
    NSArray<DmZipEntry *> *entries = zip_msl_entries(fd, st.st_size, &err);
    if (!entries) { close(fd); return err; }
    if (!entries.count) { close(fd); return shader_error(@"The downloaded archive has no msl folder."); }
    uint64_t total = 0; for (DmZipEntry *z in entries) if (!z->dir) total += z->usize;
    NSString *stage = [doc stringByAppendingPathComponent:@"msl.download"];
    [fm removeItemAtPath:stage error:nil];
    if (![fm createDirectoryAtPath:stage withIntermediateDirectories:YES attributes:nil error:&err]) { close(fd); return err; }
    uint64_t done = 0;
    for (DmZipEntry *z in entries) {
        NSString *dst = [stage stringByAppendingPathComponent:z->rel];
        if (z->dir) { if (![fm createDirectoryAtPath:dst withIntermediateDirectories:YES attributes:nil error:&err]) break; continue; }
        if (![fm createDirectoryAtPath:dst.stringByDeletingLastPathComponent withIntermediateDirectories:YES attributes:nil error:&err]) break;
        err = zip_extract(fd, z, dst, &done, total, progress); if (err) break;
    }
    close(fd);
    if (!err && ![fm fileExistsAtPath:[stage stringByAppendingPathComponent:@"msl.id"]]) err = shader_error(@"The downloaded shader libraries have no msl.id.");
    if (err) { [fm removeItemAtPath:stage error:nil]; return err; }
    return install_msl(doc);
}

@interface DmShaderDownloader : NSObject <NSURLSessionDownloadDelegate>
@property (nonatomic, copy) NSString *doc;
@property (nonatomic, copy) DmShaderProgress progress;
@property (nonatomic, copy) void (^done)(NSError *);
@property (nonatomic, strong) NSURLSession *session;
@property (nonatomic, strong) NSURLSessionDownloadTask *task;
@property (nonatomic) BOOL finished;
@end
static DmShaderDownloader *g_downloader;

@implementation DmShaderDownloader
- (void)finish:(NSError *)error {   // once, on the main queue
    dispatch_async(dispatch_get_main_queue(), ^{
        if (self.finished) return; self.finished = YES;
        [self.session finishTasksAndInvalidate];
        if (g_downloader == self) g_downloader = nil;
        fprintf(stderr, error ? "[RED] boot: shader download failed: %s\n" : "boot: shader libraries downloaded to Documents/msl\n", error.localizedDescription.UTF8String);
        self.done(error);
    });
}
- (void)URLSession:(NSURLSession *)s downloadTask:(NSURLSessionDownloadTask *)t didWriteData:(int64_t)n totalBytesWritten:(int64_t)w totalBytesExpectedToWrite:(int64_t)e {
    (void)s; (void)t; (void)n;
    double f = e > 0 ? (double)w / (double)e : -1;
    dispatch_async(dispatch_get_main_queue(), ^{ if (!self.finished) self.progress(@"Downloading", f); });
}
- (void)URLSession:(NSURLSession *)s downloadTask:(NSURLSessionDownloadTask *)t didFinishDownloadingToURL:(NSURL *)location {
    (void)s;
    NSInteger code = [t.response isKindOfClass:NSHTTPURLResponse.class] ? ((NSHTTPURLResponse *)t.response).statusCode : 0;
    if (code != 200) { [self finish:shader_error(code == 404 ? @"The shader libraries were not found in the repository's shaders release." : [NSString stringWithFormat:@"The server answered with status %ld.", (long)code])]; return; }
    NSString *zip = [self.doc stringByAppendingPathComponent:@"msl.download.archive"];   // the temporary file goes away when this method returns: move it out now
    NSFileManager *fm = NSFileManager.defaultManager; NSError *err = nil;
    [fm removeItemAtPath:zip error:nil];
    if (![fm moveItemAtURL:location toURL:[NSURL fileURLWithPath:zip] error:&err]) { [self finish:err]; return; }
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        NSError *e = unpack_msl(zip, self.doc, ^(double f) { dispatch_async(dispatch_get_main_queue(), ^{ if (!self.finished) self.progress(@"Unpacking", f); }); });
        [fm removeItemAtPath:zip error:nil];
        [self finish:e];
    });
}
- (void)URLSession:(NSURLSession *)s task:(NSURLSessionTask *)t didCompleteWithError:(NSError *)error {
    (void)s; (void)t;
    if (error) [self finish:error];   // a finished download has already gone on to unpacking
}
@end

void dm_shader_download(NSString *documents, DmShaderProgress progress, void (^done)(NSError *_Nullable error)) {
    if (g_downloader) return;   // one at a time
    g_cancel = 0;
    DmShaderDownloader *d = [DmShaderDownloader new]; g_downloader = d;
    d.doc = documents; d.progress = progress; d.done = done;
    NSURLSessionConfiguration *c = NSURLSessionConfiguration.defaultSessionConfiguration;
    c.timeoutIntervalForRequest = 30; c.timeoutIntervalForResource = 3600; c.requestCachePolicy = NSURLRequestReloadIgnoringLocalCacheData;
    NSOperationQueue *q = [NSOperationQueue new]; q.maxConcurrentOperationCount = 1;
    d.session = [NSURLSession sessionWithConfiguration:c delegate:d delegateQueue:q];
    d.task = [d.session downloadTaskWithURL:shaders_url()];
    fprintf(stderr, "boot: downloading shader libraries (%s)\n", shaders_url().absoluteString.UTF8String);
    [d.task resume];
    progress(@"Downloading", -1);
}
void dm_shader_download_cancel(void) {
    DmShaderDownloader *d = g_downloader; if (!d) return;
    g_cancel = 1; [d.task cancel];   // while unpacking, the loop sees the flag
}
