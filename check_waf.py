import pathlib,re,tarfile,io,ast,hashlib
for d in ('engine','client'):
 raw=(pathlib.Path(__file__).resolve().parent/d/'waf').read_bytes()
 header,rest=raw.split(b'#==>\n',1)
 data,tail=rest.split(b'\n#<==',1)
 print(d,'wrapper',header.decode('latin1')[3950:][-1550:],'tail',tail[:180])
 for ch,repl in zip(re.findall(b"C[123]='(..)'",header), (b'\n',b'\r',b'\0')):
  data=data.replace(ch,repl)
 archive=tarfile.open(fileobj=io.BytesIO(data[1:]),mode='r:bz2')
 names=[]; checks={}
 for ent in archive:
  assert ent.isfile() and ent.name.startswith('waflib/') and '..' not in ent.name and ent.name.endswith('.py'),ent.name
  source=archive.extractfile(ent).read()
  ast.parse(source)
  names.append(ent.name)
  for token in (b'urlopen',b'os.system',b'socket.',b'subprocess.Popen',b'/tmp/',b'base64.',b'git clone',b'http.client',b'os.environ[',b'shutil.rmtree'):
   if token in source:checks.setdefault(token,[]).append(ent.name.split('/')[-1])
 print(len(names),checks)
