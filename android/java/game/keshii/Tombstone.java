package game.keshii;

import java.nio.charset.StandardCharsets;

/** Picks signal, message and call stack out of the system's crash record (tombstone.proto), nothing more. */
final class Tombstone {
    private final byte[] b;
    private int p;
    private final int end;

    private Tombstone(byte[] b, int from, int to) {
        this.b = b;
        p = from;
        end = to;
    }

    private long varint() {
        long v = 0;
        for (int s = 0; p < end; s += 7) {
            byte c = b[p++];
            v |= (long) (c & 127) << s;
            if (c >= 0) break;
        }
        return v;
    }

    private interface Field {
        void at(int id, long number, int from, int to);
    }

    private void each(Field f) {
        while (p < end) {
            int key = (int) varint(), id = key >>> 3;
            switch (key & 7) {
                case 0 -> f.at(id, varint(), 0, 0);
                case 1 -> { p += 8; f.at(id, 0, 0, 0); }
                case 2 -> {
                    int n = (int) varint(), from = p;
                    if (n < 0 || from + n > end) return;
                    p += n;
                    f.at(id, 0, from, from + n);
                }
                case 5 -> { p += 4; f.at(id, 0, 0, 0); }
                default -> { return; }
            }
        }
    }

    private String text(int from, int to) {
        return new String(b, from, to - from, StandardCharsets.UTF_8);
    }

    static String read(byte[] all) {
        StringBuilder out = new StringBuilder();
        long[] tid = {0};
        Tombstone t = new Tombstone(all, 0, all.length);
        t.each((id, n, f, e) -> {
            if (id == 6) tid[0] = n;
            else if (id == 10) new Tombstone(all, f, e).each((i, m, a, z) -> { if (i == 2 || i == 4) out.append(t.text(a, z)).append(' '); });
            else if (id == 14) out.append(t.text(f, e)).append('\n');
        });
        out.append('\n');
        new Tombstone(all, 0, all.length).each((id, n, f, e) -> {
            if (id != 16) return;
            long[] key = {0};
            int[] body = {0, 0};
            new Tombstone(all, f, e).each((i, m, a, z) -> { if (i == 1) key[0] = m; else if (i == 2) { body[0] = a; body[1] = z; } });
            if (key[0] != tid[0]) return;
            int[] count = {0};
            new Tombstone(all, body[0], body[1]).each((i, m, a, z) -> {
                if (i != 4 || count[0]++ > 24) return;
                long[] pc = {0};
                String[] s = {"", ""};
                new Tombstone(all, a, z).each((k, v, x, y) -> { if (k == 1) pc[0] = v; else if (k == 4) s[0] = t.text(x, y); else if (k == 6) s[1] = t.text(x, y); });
                out.append(Long.toHexString(pc[0])).append(' ').append(s[1].substring(s[1].lastIndexOf('/') + 1)).append(' ').append(s[0]).append('\n');
            });
        });
        return out.toString();
    }
}
