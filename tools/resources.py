from pathlib import Path
root=Path("build/windows")
with open('build/setup.rc','w') as rc,open('build/resources.inc','w') as cpp:
 print('struct Entry{int id;const wchar_t* path;};\nconst Entry files[]={',file=cpp)
 for i,path in enumerate(sorted(f for f in root.rglob('*') if f.is_file()),101):
  print(f'{i} RCDATA "{path.resolve().as_posix()}"',file=rc)
  print(f'{{{i},L"{path.relative_to(root).as_posix()}"}},',file=cpp)
 print('};',file=cpp)
