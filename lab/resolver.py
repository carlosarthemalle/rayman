"""Identificação por metadados locais e comparação exata de NIDs."""
from base64 import b64encode
from hashlib import sha1

ALPHABET='ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+-'
CANDIDATES = """
_init_env atexit exit abort _Exit __cxa_atexit __cxa_finalize __cxa_guard_acquire
__cxa_guard_release __cxa_guard_abort __cxa_pure_virtual malloc free calloc realloc
aligned_alloc memalign memcpy memmove memset memcmp memchr strlen strcpy strcat
strncpy strncat strcmp strncmp strcasecmp strncasecmp strrchr strchr strstr strdup
strtok strspn strcspn strtol strtoul strtod atoi atol atof abs labs qsort bsearch
printf fprintf snprintf sprintf vprintf vfprintf vsnprintf vsprintf sscanf puts putchar
fopen fclose fread fwrite fseek ftell feof ferror fflush rewind fgets fputs getc fgetc
fputc remove rename time clock localtime gmtime strftime rand srand getenv
sin cos tan sqrt pow log exp floor ceil round fabs atan atan2 asin acos fmod
sinf cosf tanf sqrtf powf logf expf floorf ceilf roundf fabsf atanf atan2f asinf acosf fmodf
""".split()

def nid(name):
    suffix=bytes.fromhex('518d64a635ded8c1e6b039b1c3e55230')
    raw=sha1(name.encode('ascii')+suffix).digest()[:8][::-1]
    return b64encode(raw,altchars=b'+-').decode().rstrip('=')

KNOWN={'libc':{nid(n):n for n in CANDIDATES},
       'libkernel':{nid(n):n for n in ('__stack_chk_guard','sceKernelGetDirectMemorySize','sceKernelAllocateDirectMemory','sceKernelMapDirectMemory','sceKernelCreateSema','sceKernelUsleep','sceKernelGetProcessTimeCounter',
                                     'sceKernelGetProcessTimeCounterFrequency')}}

def index(text):
    if not text: raise ValueError('ID vazio')
    value=0
    for c in text:
        value=64*value+ALPHABET.index(c)
    return value

def resolve(tags,name,slots,undefined):
    def table(tag):
        result={}
        for t,v in tags:
            if t!=tag: continue
            key=v>>48
            if key in result: raise ValueError('ID repetido')
            result[key]=name(v&0xffffffff)
        return result
    libs,modules=table(0x61000049),table(0x61000045)
    result={}
    for symbol in sorted(set(slots.values())|set(undefined)):
        token,lib,mod=symbol.split('#')
        library=libs[index(lib)]
        result[symbol]=dict(library=library,module=modules[index(mod)],
                            name=KNOWN.get(library,{}).get(token),
                            rela=undefined.get(symbol,0),slots=[])
    for slot,symbol in slots.items():
        result[symbol]['slots'].append(hex(slot))
    return result
