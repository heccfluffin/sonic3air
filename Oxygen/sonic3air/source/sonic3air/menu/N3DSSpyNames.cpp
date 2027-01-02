/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: what the CPU players of Eggspionage are called this time (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "sonic3air/pch.h"

#if defined(PLATFORM_3DS)

#include "sonic3air/menu/N3DSSpyNames.h"


namespace n3ds
{
	namespace spygame
	{
		namespace
		{
			// Everybody here could be Mildred's neighbor or Otto's bowling partner (celi's wish)
			const char* const NAMES[] =
			{
				"BARNABY", "GERTRUDE", "CLARENCE", "WINIFRED", "BARTHOLOMEW", "REGINALD", "GLADYS", "HUMPHREY", "PRUDENCE", "NIGEL", "ETHEL",
				"CORNELIUS", "BEATRICE", "ALOYSIUS", "MILDRED", "PERCIVAL", "EUNICE", "THADDEUS", "HORTENSE", "MORTIMER", "BLANCHE",
				"ARCHIBALD", "PHYLLIS", "CUTHBERT", "MURIEL", "ALGERNON", "IRMGARD", "ZEBEDEE", "ABNER", "ADA", "ADELAIDE", "AGATHA", "ALBERT",
				"ALFRED", "ALMA", "AMBROSE", "ARNOLD", "ARTHUR", "AUGUSTA", "AUGUST", "BARNEY", "BASIL", "BERNICE", "BERTRAM", "BERTRAND",
				"BESSIE", "BETSY", "BORIS", "BRUNHILDE", "BRUNO", "BURTON", "BYRON", "CALVIN", "CECIL", "CEDRIC", "CHESTER", "CLARA", "CLAUS",
				"CLEMENT", "CLOTILDE", "CONRAD", "CONSTANCE", "CORA", "CRISPIN", "CYRIL", "DAPHNE", "DELBERT", "DELORES", "DEXTER", "DIETRICH",
				"DOROTHY", "DOUGLAS", "DUDLEY", "DUNSTAN", "EARL", "EDITH", "EDMUND", "EDNA", "EDWIN", "EFFIE", "ELMER", "ELSIE", "ELVIRA",
				"ENID", "ERNEST", "ERNESTINE", "ESTHER", "EUGENE", "EUGENIA", "EUSTACE", "EVERETT", "FELIX", "FERDINAND", "FLORENCE", "FLOYD",
				"FRANKLIN", "FRITZ", "FRIEDA", "GEOFFREY", "GERALD", "GERALDINE", "GERTIE", "GODFREY", "GRETA", "GRISELDA", "GROVER",
				"GUNTHER", "GUSTAV", "GWENDOLYN", "HAMISH", "HAROLD", "HARRIET", "HARVEY", "HATTIE", "HECTOR", "HEDWIG", "HELGA", "HENRIETTA",
				"HERBERT", "HERMAN", "HESTER", "HILDEGARD", "HOMER", "HORACE", "HORATIO", "HOWARD", "HUBERT", "IDA", "IGNATIUS", "IGOR",
				"INGRID", "IRMA", "IRVING", "ISIDORE", "IVY", "JASPER", "JEMIMA", "JEROME", "JETHRO", "JOSEPHINE", "JUDITH", "KARL", "KLAUS",
				"KONRAD", "LAVINIA", "LEOPOLD", "LEROY", "LESTER", "LLOYD", "LORETTA", "LOTTIE", "LOUISE", "LUCILLE", "LUDWIG", "LUTHER",
				"MAGNUS", "MARGE", "MARTHA", "MARVIN", "MATILDA", "MAUDE", "MAVIS", "MAXINE", "MELVIN", "MERLE", "MILLICENT", "MINERVA",
				"MIRIAM", "MONTAGUE", "MORRIS", "MURRAY", "MYRTLE", "NADINE", "NEVILLE", "NORA", "NORMA", "NORMAN", "OCTAVIA", "OLAF", "OLGA",
				"OLIVE", "OPAL", "ORVILLE", "OSCAR", "OSWALD", "OTIS", "PEARL", "PENELOPE", "PETUNIA", "PHILOMENA", "PHINEAS", "PRISCILLA",
				"RALPH", "RANDOLPH", "RAYMOND", "RHODA", "RODERICK", "ROLAND", "ROSALIND", "ROSCOE", "RUDOLF", "RUFUS", "RUTH", "SAMSON",
				"SEYMOUR", "SHELDON", "SIDNEY", "SIEGFRIED", "SIGMUND", "SILAS", "STANLEY", "SYLVESTER", "SYBIL", "TABITHA", "THELMA",
				"THEODORE", "TILLIE", "TOBIAS", "ULRICH", "URSULA", "VELMA", "VERA", "VERNON", "VICTOR", "VIOLA", "VIRGIL", "VIRGINIA",
				"WALBURGA", "WALDEMAR", "WALLACE", "WALTER", "WENDELL", "WILBUR", "WILFRED", "WILHELMINA", "WINSTON", "WOLFGANG", "YVETTE",
				"ZELMA"
			};
			const uint32 NUM_NAMES = (uint32)(sizeof(NAMES) / sizeof(NAMES[0]));

			// Seldom, and never two of them in the same round
			const char* const OLD_FRIENDS[] = { "OGILVIE", "MAURICE", "JULIAN", "WHEATLEY" };
			const uint32 NUM_OLD_FRIENDS = (uint32)(sizeof(OLD_FRIENDS) / sizeof(OLD_FRIENDS[0]));

			uint32 roll(uint32& random)
			{
				random = random * 1664525u + 1013904223u;
				return (random >> 8) ^ (random >> 20);
			}
		}

		void drawNames(uint32 seed, const std::vector<bool>& canChange, std::vector<std::string>& names)
		{
			const auto isTaken = [&](const std::string& name, size_t except)
			{
				for (size_t k = 0; k < names.size(); ++k)
				{
					if (k != except && names[k] == name)
						return true;
				}
				return false;
			};
			bool hasOldFriend = false;
			for (size_t k = 0; k < names.size() && k < canChange.size(); ++k)
			{
				if (!canChange[k])
					continue;
				uint32 random = (seed ^ 0x3a9d5c17u ^ (uint32)(k * 0x1f35ab69u)) * 2654435761u;		// Each one on their own, no matter who else there is
				roll(random);
				// Some stay who they are: one knows them by now
				if ((roll(random) % 4) == 0 && !isTaken(names[k], k))
					continue;
				if (!hasOldFriend && (roll(random) % 60) == 0)
				{
					names[k] = OLD_FRIENDS[roll(random) % NUM_OLD_FRIENDS];
					hasOldFriend = true;
					continue;
				}
				uint32 index = roll(random) % NUM_NAMES;
				for (uint32 tries = 0; tries < NUM_NAMES && isTaken(NAMES[index], k); ++tries)
					index = (index + 1) % NUM_NAMES;
				names[k] = NAMES[index];
			}
		}
	}
}

#endif
