#ifndef FS_H
#define FS_H

#include <stddef.h>
#include <stdint.h>

#define FS_MAX_NAME      64
#define FS_MAX_CHILDREN  32
#define FS_MAX_NODES    256
#define FS_MAX_DATA    4096   /* Max bytes per file */

typedef enum {
    NODE_DIR  = 0,
    NODE_FILE = 1,
} node_type_t;

typedef struct fs_node {
    char         name[FS_MAX_NAME];
    node_type_t  type;
    char         data[FS_MAX_DATA];
    size_t       data_len;
    int          children[FS_MAX_CHILDREN];  /* indices into node pool */
    int          num_children;
    int          parent;                     /* index of parent node   */
    int          in_use;
} fs_node_t;

void  fs_init(void);

/* Returns index of cwd */
int   fs_get_cwd(void);
void  fs_set_cwd(int idx);

/* Path resolution */
int   fs_resolve(const char *path);   /* returns node index or -1 */

/* Operations */
int   fs_mkdir(const char *name);
int   fs_touch(const char *name);
int   fs_rm(const char *name);
int   fs_rmdir(const char *name);
int   fs_write(const char *name, const char *data, size_t len);
int   fs_read(const char *name, char *buf, size_t bufsz);
int   fs_ls(char *out, size_t outsz);
int   fs_cd(const char *path);
void  fs_pwd(char *buf, size_t bufsz);

/* Node access */
fs_node_t *fs_get_node(int idx);

#endif
