// Dumps the ConnectionRoom.createRoom() table selection.
//
// Compiled against the UNMODIFIED upstream ConnectionRoom.java with stubs for
// its six concrete rooms and for Room/Level/Dungeon/Reflection (see
// gen_connection_golden.py). The probe Long() after each selection pins the
// RNG stream, so a table or draw-order divergence is visible even when the
// same room is picked.

import com.shatteredpixel.shatteredpixeldungeon.Dungeon;
import com.shatteredpixel.shatteredpixeldungeon.levels.rooms.connection.ConnectionRoom;
import com.watabou.utils.Random;

public class GenConnectionGolden {

	public static void main(String[] args) {
		StringBuilder sb = new StringBuilder();
		sb.append("# ConnectionRoom.createRoom() golden -- do not edit by hand.\n");
		for (int depth = 1; depth <= 26; depth++) {
			Random.resetGenerators();
			Random.pushGenerator(0x5EEDL + depth);
			Dungeon.depth = depth;
			for (int i = 0; i < 8; i++) {
				ConnectionRoom r = ConnectionRoom.createRoom();
				sb.append("CONN ").append(depth).append(' ').append(i)
					.append(' ').append(r.getClass().getName()).append(' ')
					.append(Random.Long()).append('\n');
			}
		}
		System.out.print(sb);
	}
}
