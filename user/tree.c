#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "user/user.h"

char*
displayname(char *path)
{
  static char name[DIRSIZ + 2];
  char *p;

  // Special case: root
  if(path[0] == '/' && path[1] == 0){
    name[0] = '/';
    name[1] = 0;
    return name;
  }

  // Find last component
  for(p = path + strlen(path); p >= path && *p != '/'; p--)
    ;
  p++;

  // Keep "." and ".." as they are
  if(strcmp(p, ".") == 0 || strcmp(p, "..") == 0){
    memmove(name, p, strlen(p) + 1);
    return name;
  }

  // Copy last component
  if(strlen(p) >= DIRSIZ){
    memmove(name, p, DIRSIZ);
    name[DIRSIZ] = 0;
  } else {
    memmove(name, p, strlen(p) + 1);
  }

  return name;
}

void
print_indent(int depth)
{
  for(int i = 0; i < depth; i++)
    printf("  ");
}

void
tree(char *path, int depth)
{
  int fd;
  struct stat st;
  struct dirent de;
  char buf[512], *p;

  if(stat(path, &st) < 0){
    fprintf(2, "tree: cannot stat %s\n", path);
    return;
  }

  print_indent(depth);
  if(st.type == T_DIR)
    printf("%s/\n", displayname(path));
  else
    printf("%s\n", displayname(path));

  if(st.type != T_DIR)
    return;

  if((fd = open(path, 0)) < 0){
    fprintf(2, "tree: cannot open %s\n", path);
    return;
  }

  if(strlen(path) + 1 + DIRSIZ + 1 > sizeof(buf)){
    fprintf(2, "tree: path too long %s\n", path);
    close(fd);
    return;
  }

  strcpy(buf, path);
  p = buf + strlen(buf);

  // Add '/' only if needed
  if(!(p > buf && *(p - 1) == '/')){
    *p = '/';
    p++;
  }

  while(read(fd, &de, sizeof(de)) == sizeof(de)){
    if(de.inum == 0)
      continue;

    if(strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
      continue;

    memmove(p, de.name, DIRSIZ);
    p[DIRSIZ] = 0;

    if(stat(buf, &st) < 0){
      fprintf(2, "tree: cannot stat %s\n", buf);
      continue;
    }

    tree(buf, depth + 1);
  }

  close(fd);
}

int
main(int argc, char *argv[])
{
  if(argc > 2){
    fprintf(2, "usage: tree [directory]\n");
    exit(1);
  }

  if(argc == 1)
    tree(".", 0);
  else
    tree(argv[1], 0);

  exit(0);
}
