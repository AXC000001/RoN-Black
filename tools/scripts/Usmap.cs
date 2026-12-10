using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;

// Lector/escritor minimo de .usmap (version 4, sin compresion) para quitar propiedades.
public class UsmapProp { public ushort Index; public byte ArrayDim; public int Name; public byte[] Type; }
public class UsmapStruct { public int Name; public int Super; public ushort PropCount; public List<UsmapProp> Props = new List<UsmapProp>(); }

public class Usmap
{
    public byte[] Pre;          // cabecera hasta compression method incluido
    public List<string> Names = new List<string>();
    public byte[] EnumBlock;    // enums sin tocar
    public List<UsmapStruct> Structs = new List<UsmapStruct>();
    public byte[] Tail;         // extensiones finales sin tocar
    byte version;

    public static Usmap Load(string path)
    {
        var u = new Usmap();
        var all = File.ReadAllBytes(path);
        var r = new BinaryReader(new MemoryStream(all));
        if (r.ReadUInt16() != 0x30C4) throw new Exception("magic");
        u.version = r.ReadByte();
        if (u.version >= 1) { int hasVer = r.ReadInt32(); if (hasVer != 0) throw new Exception("versioning no soportado"); }
        byte comp = r.ReadByte(); if (comp != 0) throw new Exception("comprimido");
        int pos = (int)r.BaseStream.Position; u.Pre = all.Take(pos).ToArray();
        r.ReadUInt32(); r.ReadUInt32();
        int payloadStart = (int)r.BaseStream.Position;
        int nNames = r.ReadInt32();
        for (int i = 0; i < nNames; i++) { int len = u.version >= 2 ? r.ReadUInt16() : r.ReadByte(); u.Names.Add(Encoding.UTF8.GetString(r.ReadBytes(len))); }
        int enumStart = (int)r.BaseStream.Position;
        int nEnums = r.ReadInt32();
        for (int i = 0; i < nEnums; i++)
        {
            r.ReadInt32();
            int n = u.version >= 3 ? r.ReadUInt16() : r.ReadByte();
            for (int j = 0; j < n; j++) { if (u.version >= 4) r.ReadInt64(); r.ReadInt32(); }
        }
        int enumEnd = (int)r.BaseStream.Position;
        u.EnumBlock = all.Skip(enumStart).Take(enumEnd - enumStart).ToArray();
        int nStructs = r.ReadInt32();
        for (int i = 0; i < nStructs; i++)
        {
            var s = new UsmapStruct { Name = r.ReadInt32(), Super = r.ReadInt32(), PropCount = r.ReadUInt16() };
            int ser = r.ReadUInt16();
            for (int j = 0; j < ser; j++)
            {
                var p = new UsmapProp { Index = r.ReadUInt16(), ArrayDim = r.ReadByte(), Name = r.ReadInt32() };
                var ms = new MemoryStream(); ReadType(r, new BinaryWriter(ms)); p.Type = ms.ToArray();
                s.Props.Add(p);
            }
            u.Structs.Add(s);
        }
        int tailStart = (int)r.BaseStream.Position;
        u.Tail = all.Skip(tailStart).ToArray();
        return u;
    }

    static void ReadType(BinaryReader r, BinaryWriter w)
    {
        byte t = r.ReadByte(); w.Write(t);
        switch (t)
        {
            case 9: w.Write(r.ReadInt32()); break;                         // Struct
            case 26: ReadType(r, w); w.Write(r.ReadInt32()); break;        // Enum
            case 8: case 25: case 28: ReadType(r, w); break;               // Array, Set, Optional
            case 24: ReadType(r, w); ReadType(r, w); break;                // Map
        }
    }

    public void Save(string path)
    {
        var ms = new MemoryStream(); var w = new BinaryWriter(ms);
        w.Write(Names.Count);
        foreach (var n in Names) { var b = Encoding.UTF8.GetBytes(n); if (version >= 2) w.Write((ushort)b.Length); else w.Write((byte)b.Length); w.Write(b); }
        w.Write(EnumBlock);
        w.Write(Structs.Count);
        foreach (var s in Structs)
        {
            w.Write(s.Name); w.Write(s.Super); w.Write(s.PropCount); w.Write((ushort)s.Props.Count);
            foreach (var p in s.Props) { w.Write(p.Index); w.Write(p.ArrayDim); w.Write(p.Name); w.Write(p.Type); }
        }
        w.Write(Tail);
        var payload = ms.ToArray();
        var o = new BinaryWriter(File.Create(path));
        o.Write(Pre); o.Write((uint)payload.Length); o.Write((uint)payload.Length); o.Write(payload); o.Close();
    }

    public UsmapStruct Find(string name) { return Structs.FirstOrDefault(s => Names[s.Name] == name); }
    public string N(int i) { return i < 0 ? "" : Names[i]; }

    public string Describe(string name)
    {
        var sb = new StringBuilder();
        var s = Find(name); if (s == null) return "no existe " + name;
        sb.AppendLine(string.Format("{0} : {1}  PropCount={2}", name, N(s.Super), s.PropCount));
        foreach (var p in s.Props) sb.AppendLine(string.Format("  [{0}] {1} (dim {2}) type={3}", p.Index, N(p.Name), p.ArrayDim, TypeStr(p.Type)));
        return sb.ToString();
    }
    string TypeStr(byte[] t) { int i = 0; return TS(t, ref i); }
    string TS(byte[] t, ref int i)
    {
        byte k = t[i++];
        switch (k)
        {
            case 9: { int n = BitConverter.ToInt32(t, i); i += 4; return "Struct<" + Names[n] + ">"; }
            case 26: { var inner = TS(t, ref i); int n = BitConverter.ToInt32(t, i); i += 4; return "Enum<" + Names[n] + ":" + inner + ">"; }
            case 8: return "Array<" + TS(t, ref i) + ">";
            case 25: return "Set<" + TS(t, ref i) + ">";
            case 28: return "Optional<" + TS(t, ref i) + ">";
            case 24: { var a = TS(t, ref i); var b = TS(t, ref i); return "Map<" + a + "," + b + ">"; }
            default: return "T" + k;
        }
    }

    public IEnumerable<string> StructsWithProp(string prop)
    {
        foreach (var s in Structs) if (s.Props.Any(p => N(p.Name) == prop)) yield return N(s.Name);
    }

    // Quita propiedades por nombre del struct indicado y recompacta indices.
    public void Remove(string structName, string[] props)
    {
        var s = Find(structName); if (s == null) throw new Exception("no existe " + structName);
        foreach (var pn in props)
        {
            var p = s.Props.FirstOrDefault(x => N(x.Name) == pn); if (p == null) throw new Exception(structName + " no tiene " + pn);
            int dim = p.ArrayDim; ushort idx = p.Index;
            s.Props.Remove(p);
            foreach (var q in s.Props) if (q.Index > idx) q.Index = (ushort)(q.Index - dim);
            s.PropCount = (ushort)(s.PropCount - dim);
        }
    }

    // Inserta una propiedad "fantasma" (para cuando el juego quito una propiedad).
    public void InsertDummy(string structName, int atIndex, string typeLikeProp)
    {
        var s = Find(structName);
        var like = s.Props.First(x => N(x.Name) == typeLikeProp);
        foreach (var q in s.Props) if (q.Index >= atIndex) q.Index++;
        int nameIdx = Names.IndexOf("Dummy_" + atIndex); if (nameIdx < 0) { Names.Add("Dummy_" + atIndex); nameIdx = Names.Count - 1; }
        s.Props.Add(new UsmapProp { Index = (ushort)atIndex, ArrayDim = 1, Name = nameIdx, Type = like.Type });
        s.Props.Sort((a, b) => a.Index.CompareTo(b.Index));
        s.PropCount++;
    }
}
