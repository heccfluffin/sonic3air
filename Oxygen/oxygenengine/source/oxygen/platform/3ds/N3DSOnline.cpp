/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Sonic Gear's online mode (see header).
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSOnline.h"
#include "oxygen/platform/3ds/N3DSFileWriter.h"
#include "oxygen/platform/3ds/N3DSFriends.h"
#include "oxygen/platform/3ds/N3DSHttp.h"
#include "oxygen/platform/3ds/N3DSInternet.h"

#if !defined(N3DS_HOST_TEST)
	#include "oxygen_netcore/network/Sockets.h"
	#include <3ds.h>
#endif

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>


namespace n3ds
{
	namespace online
	{
		namespace
		{
			// Not the letters that look like digits, or like each other
			const char* const LETTERS = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
			const int NUM_LETTERS = (int)CODE_LENGTH - 1;		// Without the last one

			const size_t CODE_SIZE = 7;
			const uint8_t MAGIC[5] = { 'S', '3', 'A', 'G', 1 };

			// The usual SHA-256 (FIPS 180-4), for short texts
			std::array<uint8_t, 32> getSha256(std::vector<uint8_t> data)
			{
				static const uint32_t K[64] =
				{
					0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
					0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
					0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
					0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
				};
				uint32_t state[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
				const uint64_t bits = (uint64_t)data.size() * 8;
				data.push_back(0x80);
				while (data.size() % 64 != 56)
					data.push_back(0);
				for (int k = 7; k >= 0; --k)
					data.push_back((uint8_t)(bits >> (k * 8)));

				const auto rotate = [](uint32_t value, int count) { return (value >> count) | (value << (32 - count)); };
				for (size_t block = 0; block < data.size(); block += 64)
				{
					uint32_t w[64];
					for (int k = 0; k < 16; ++k)
						w[k] = ((uint32_t)data[block + k * 4] << 24) | ((uint32_t)data[block + k * 4 + 1] << 16) | ((uint32_t)data[block + k * 4 + 2] << 8) | data[block + k * 4 + 3];
					for (int k = 16; k < 64; ++k)
						w[k] = w[k - 16] + w[k - 7] + (rotate(w[k - 15], 7) ^ rotate(w[k - 15], 18) ^ (w[k - 15] >> 3)) + (rotate(w[k - 2], 17) ^ rotate(w[k - 2], 19) ^ (w[k - 2] >> 10));
					uint32_t v[8];
					std::copy(state, state + 8, v);
					for (int k = 0; k < 64; ++k)
					{
						const uint32_t first = v[7] + (rotate(v[4], 6) ^ rotate(v[4], 11) ^ rotate(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[k] + w[k];
						const uint32_t second = (rotate(v[0], 2) ^ rotate(v[0], 13) ^ rotate(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
						for (int n = 7; n > 0; --n)
							v[n] = v[n - 1];
						v[4] += first;
						v[0] = first + second;
					}
					for (int k = 0; k < 8; ++k)
						state[k] += v[k];
				}
				std::array<uint8_t, 32> result;
				for (int k = 0; k < 32; ++k)
					result[k] = (uint8_t)(state[k / 4] >> (24 - (k % 4) * 8));
				return result;
			}

			void writeCode(std::vector<uint8_t>& data, Code code)
			{
				for (size_t k = 0; k < CODE_SIZE; ++k)
					data.push_back((uint8_t)(code >> (k * 8)));
			}

			Code readCode(const uint8_t* data)
			{
				Code code = 0;
				for (size_t k = 0; k < CODE_SIZE; ++k)
					code |= (Code)data[k] << (k * 8);
				return code;
			}

			// Two letters next to each other that got swapped are noticed as well, almost always
			int getCheck(Code code)
			{
				int sum = 7;
				for (int k = 0; k < NUM_LETTERS; ++k)
					sum += (int)((code >> (k * 5)) & 0x1f) * (k * 2 + 3);
				return sum % 32;
			}
		}

		Code getCode(const Key& key)
		{
			static const char* const TEXT = "Sonic Gear friend code";
			std::vector<uint8_t> data(TEXT, TEXT + strlen(TEXT));
			data.insert(data.end(), key.begin(), key.end());
			return readCode(getSha256(data).data()) & 0x7fffffffffffffull;
		}

		char getLetter(int value)
		{
			return LETTERS[value & 0x1f];
		}

		int getLetterValue(char letter)
		{
			if (letter >= 'a' && letter <= 'z')
				letter = (char)(letter - 'a' + 'A');
			if (letter == 'O')
				letter = '0';
			else if (letter == 'I' || letter == 'L')
				letter = '1';
			const char* found = (letter == 0) ? nullptr : strchr(LETTERS, letter);
			return (nullptr == found) ? -1 : (int)(found - LETTERS);
		}

		std::string formatCode(Code code)
		{
			std::string text;
			for (int k = NUM_LETTERS - 1; k >= 0; --k)
			{
				text += getLetter((int)(code >> (k * 5)));
				if (k == 7 || k == 3)
					text += '-';
			}
			return text + getLetter(getCheck(code));
		}

		Code parseCode(const std::string& text)
		{
			std::vector<int> values;
			for (const char letter : text)
			{
				if (letter == '-' || letter == ' ')
					continue;
				const int value = getLetterValue(letter);
				if (value < 0)
					return 0;
				values.push_back(value);
			}
			if (values.size() != CODE_LENGTH)
				return 0;
			Code code = 0;
			for (int k = 0; k < NUM_LETTERS; ++k)
				code = (code << 5) | (Code)values[k];
			return (getCheck(code) == values.back()) ? code : 0;
		}

		std::vector<uint8_t> makeRequest(const Key& key, const std::vector<Code>& contacts, const std::vector<uint8_t>& note)
		{
			std::vector<uint8_t> data(MAGIC, MAGIC + sizeof(MAGIC));
			data.insert(data.end(), key.begin(), key.end());
			const size_t count = std::min<size_t>(contacts.size(), MAX_CONTACTS);
			data.push_back((uint8_t)count);
			for (size_t k = 0; k < count; ++k)
				writeCode(data, contacts[k]);
			data.push_back((uint8_t)note.size());
			data.insert(data.end(), note.begin(), note.end());
			return data;
		}

		bool readAnswer(const std::string& answer, int& outPause, std::vector<Letter>& outLetters)
		{
			outLetters.clear();
			const uint8_t* data = (const uint8_t*)answer.data();
			if (answer.size() < sizeof(MAGIC) + 2 || memcmp(data, MAGIC, sizeof(MAGIC)) != 0)
				return false;
			outPause = data[5];
			size_t position = 7;
			for (int k = 0; k < data[6]; ++k)
			{
				if (position + CODE_SIZE + 1 > answer.size())
					return false;
				Letter letter;
				letter.mFrom = readCode(data + position);
				const size_t size = data[position + CODE_SIZE];
				position += CODE_SIZE + 1;
				if (position + size > answer.size())
					return false;
				letter.mNote.assign(data + position, data + position + size);
				position += size;
				outLetters.push_back(letter);
			}
			return true;
		}

		Contacts::Result Contacts::add(Code code)
		{
			if (code == getCode(mKey))
				return Result::OWN_CODE;
			for (const Contact& contact : mContacts)
			{
				if (contact.mCode == code)
					return Result::KNOWN;
			}
			if (mContacts.size() >= MAX_CONTACTS)
				return Result::FULL;
			Contact contact;
			contact.mCode = code;
			mContacts.push_back(contact);
			mHasChanged = true;
			return Result::ADDED;
		}

		bool Contacts::remove(Code code)
		{
			for (size_t k = 0; k < mContacts.size(); ++k)
			{
				if (mContacts[k].mCode != code)
					continue;
				mContacts.erase(mContacts.begin() + k);
				mHasChanged = true;
				return true;
			}
			return false;
		}

		bool Contacts::onNote(Code from, uint64_t id, const std::string& name)
		{
			Contact* sender = nullptr;
			for (Contact& contact : mContacts)
			{
				if (contact.mCode == from)
					sender = &contact;
				else if (id == 0 || contact.mId == id)
					return false;
			}
			if (nullptr == sender)
				return false;
			if (sender->mId != id || sender->mName != name)
			{
				sender->mId = id;
				sender->mName = name;
				mHasChanged = true;
			}
			return true;
		}

		std::vector<Code> Contacts::getCodes() const
		{
			std::vector<Code> codes;
			for (const Contact& contact : mContacts)
				codes.push_back(contact.mCode);
			return codes;
		}

		std::string Contacts::save() const
		{
			std::string text = "# The Sonic Gear's online mode. Keep the key to yourself: whoever has it can use your friend code!\nkey ";
			char buffer[64];
			for (const uint8_t value : mKey)
			{
				snprintf(buffer, sizeof(buffer), "%02x", value);
				text += buffer;
			}
			text += "\n";
			for (const Contact& contact : mContacts)
			{
				snprintf(buffer, sizeof(buffer), " %016llx ", (unsigned long long)contact.mId);
				text += "friend " + formatCode(contact.mCode) + buffer + contact.mName + "\n";
			}
			return text;
		}

		bool Contacts::load(const std::string& text)
		{
			bool hasKey = false;
			mContacts.clear();
			for (size_t start = 0; start < text.size(); )
			{
				size_t end = text.find('\n', start);
				if (end == std::string::npos)
					end = text.size();
				std::string line = text.substr(start, end - start);
				start = end + 1;
				if (!line.empty() && line.back() == '\r')
					line.pop_back();

				if (line.compare(0, 4, "key ") == 0)
				{
					if (line.size() != 4 + mKey.size() * 2)
						continue;
					hasKey = true;
					for (size_t k = 0; k < mKey.size() && hasKey; ++k)
					{
						unsigned int value = 0;
						hasKey = (sscanf(line.c_str() + 4 + k * 2, "%2x", &value) == 1);
						mKey[k] = (uint8_t)value;
					}
				}
				else if (line.compare(0, 7, "friend ") == 0)
				{
					char codeText[32] = { 0 };
					unsigned long long id = 0;
					int length = 0;
					if (sscanf(line.c_str() + 7, "%31s %16llx%n", codeText, &id, &length) < 1)
						continue;
					Contact contact;
					contact.mCode = parseCode(codeText);
					if (contact.mCode == 0 || mContacts.size() >= MAX_CONTACTS)
						continue;
					contact.mId = id;
					if (length > 0 && line.size() > 7 + (size_t)length + 1)
						contact.mName = line.substr(7 + length + 1, 48);
					mContacts.push_back(contact);
				}
			}
			mHasChanged = false;
			return hasKey;
		}


	#if !defined(N3DS_HOST_TEST)

		namespace
		{
			// Where the letter box is. The file is for those who run their own
			const char* const DEFAULT_SERVER = "https://sonic3air3ds.heccfluffin.workers.dev";
			const char* const SERVER_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_online_server.txt";
			const char* const FILE_PATH = "sdmc:/3ds/sonic3air/savedata/3ds_online.txt";

			const uint64_t HURRY_PAUSE = 2500;			// If something is on its way
			const uint64_t THERE_TIME = 70 * 1000;

			LightLock gLock;
			bool gPrepared = false;
			bool gHasKey = false;
			Contacts gContacts;							// With the lock, like the next one
			struct Presence
			{
				uint64_t mId = 0;
				uint64_t mTime = 0;
			};
			std::vector<Presence> gPresences;
			std::string gServer;
			std::string gProblem;						// With the lock
			std::atomic<bool> gWanted(false);
			std::atomic<bool> gExit(false);
			std::atomic<bool> gThreadRunning(false);
			std::atomic<bool> gUsingNetwork(false);
			std::atomic<bool> gRetry(false);
			std::atomic<State> gState(State::OFF);
			http::Progress gProgress;

			struct Locked
			{
				Locked()  { LightLock_Lock(&gLock); }
				~Locked() { LightLock_Unlock(&gLock); }
			};

			std::string readFile(const char* path)
			{
				std::string text;
				FILE* file = fopen(path, "rb");
				if (nullptr != file)
				{
					text.resize(8192);
					text.resize(fread(&text[0], 1, text.size(), file));
					fclose(file);
				}
				return text;
			}

			void saveContacts()		// Main thread
			{
				std::string text;
				{
					Locked lock;
					if (!gContacts.mHasChanged || !gHasKey)
						return;
					gContacts.mHasChanged = false;
					text = gContacts.save();
				}
				n3ds::filewriter::writeFile(FILE_PATH, std::vector<uint8_t>(text.begin(), text.end()), [](bool success, uint32_t)
				{
					if (!success)
						RMX_LOG_INFO("Online: could not save " << FILE_PATH);
				});
			}

			bool makeKey(Key& outKey)
			{
				uint8_t random[32] = { 0 };
				if (R_FAILED(sslcInit(0)))
					return false;
				const Result result = sslcGenerateRandomData(random, sizeof(random));
				sslcExit();
				if (R_FAILED(result) || std::all_of(random, random + sizeof(random), [](uint8_t value) { return value == 0; }))
					return false;
				std::vector<uint8_t> data(random, random + sizeof(random));
				for (const uint64_t more : { (uint64_t)svcGetSystemTick(), (uint64_t)osGetTime() })
				{
					for (int k = 0; k < 8; ++k)
						data.push_back((uint8_t)(more >> (k * 8)));
				}
				const std::array<uint8_t, 32> hash = getSha256(data);
				std::copy(hash.begin(), hash.begin() + outKey.size(), outKey.begin());
				return true;
			}

			// With the first use, so nothing gets made for those who never go online
			void prepare()
			{
				if (gPrepared)
					return;
				gPrepared = true;
				LightLock_Init(&gLock);

				gServer = getServerAddress();

				const std::string text = readFile(FILE_PATH);
				gHasKey = gContacts.load(text);
				if (!gHasKey)
				{
					gHasKey = makeKey(gContacts.mKey);
					gContacts.mHasChanged = true;
					RMX_LOG_INFO("Online: " << (gHasKey ? "made a new friend code" : "couldn't make a friend code"));
					saveContacts();
				}
			}

			void setProblem(const std::string& problem)
			{
				Locked lock;
				gProblem = problem;
			}

			// Leaves the note and takes the others'. Returns how long to wait until the next time, in milliseconds
			uint64_t visit(int& failures)
			{
				Key key;
				std::vector<Code> codes;
				{
					Locked lock;
					key = gContacts.mKey;
					codes = gContacts.getCodes();
				}
				const std::vector<uint8_t> request = makeRequest(key, codes, friends::makeOnlineNote());
				std::string answer;
				int pause = 0;
				std::vector<Letter> letters;
				gProgress.mCancel = false;
				const http::Result result = http::post(gServer + "/v1/notes", request, answer, &gProgress, MAX_ANSWER_SIZE);
				if (!gWanted || gExit)
					return 0;
				if (!result.mSuccess || !readAnswer(answer, pause, letters))
				{
					++failures;
					if (result.mStatusCode == 0 && !internet::isConnected())
						internet::request();
					const bool full = (result.mStatusCode == 429);		// Today's free visits are used up
					setProblem(full ? "The server is full for today. Try again tomorrow!" : result.mSuccess ? "The server's answer doesn't make sense. Is there a newer build?" : result.mError);
					if (gState != State::FAILED)
						RMX_LOG_INFO("Online: " << (result.mSuccess ? std::string("wrong answer") : result.mError) << " (" << (int)result.mStatusCode << ")");
					if (failures >= 2 || gState != State::CONNECTED)		// One lost visit is nothing special
						gState = State::FAILED;
					return full ? 600 * 1000 : (uint64_t)std::min(5 << std::min(failures, 5), 120) * 1000;
				}

				failures = 0;
				if (gState != State::CONNECTED)
					RMX_LOG_INFO("Online: connected, " << letters.size() << " of " << codes.size() << " friends are there");
				gState = State::CONNECTED;
				const uint64_t now = friends::getTime();
				for (const Letter& letter : letters)
				{
					uint64_t pageFrom = 0;
					std::vector<uint8_t> page;
					if (friends::readPage(letter.mNote.data(), letter.mNote.size(), pageFrom, page))
					{
						// Only from who it says, as with the notes
						bool isKnown = false;
						{
							Locked lock;
							for (const Contact& contact : gContacts.getAll())
								isKnown = isKnown || (contact.mCode == letter.mFrom && contact.mId == pageFrom);
							for (Presence& presence : gPresences)
								presence.mTime = (isKnown && presence.mId == pageFrom) ? now : presence.mTime;
						}
						if (isKnown)
							friends::onOnlinePage(pageFrom, page);
						continue;
					}
					friends::Note note;
					if (!friends::readNote(letter.mNote.data(), letter.mNote.size(), note))
						continue;
					{
						Locked lock;
						if (!gContacts.onNote(letter.mFrom, note.mId, note.mName))
							continue;
						auto it = std::find_if(gPresences.begin(), gPresences.end(), [&](const Presence& other) { return other.mId == note.mId; });
						if (it == gPresences.end())
							it = gPresences.insert(gPresences.end(), Presence());
						it->mId = note.mId;
						it->mTime = now;
					}
					friends::onOnlineNote(note);
				}
				return (uint64_t)std::min(std::max(pause, 2), 60) * 1000;
			}

			void threadFunc(void*)
			{
				uint64_t last = 0;
				uint64_t pause = 0;
				int failures = 0;
				while (!gExit)
				{
					if (!gWanted)
					{
						if (gUsingNetwork)
						{
							http::closeConnections();
							gUsingNetwork = false;
						}
						failures = 0;
						last = pause = 0;
						svcSleepThread(50 * 1000 * 1000);
						continue;
					}
					const uint64_t now = friends::getTime();
					const bool hurry = (failures == 0 && friends::isInAHurry());
					if (gRetry && now > last + 1000)
						failures = 0;
					else if (now < last + (hurry ? std::min(pause, HURRY_PAUSE) : pause))
					{
						svcSleepThread(50 * 1000 * 1000);
						continue;
					}
					gRetry = false;
					gUsingNetwork = true;
					if (!gWanted)			// Just now
						continue;
					last = now;
					pause = visit(failures);
				}
				http::closeConnections();
				gUsingNetwork = false;
				gThreadRunning = false;
			}
		}

		std::string getServerAddress()
		{
			std::string server = DEFAULT_SERVER;
			std::string own = readFile(SERVER_PATH);
			own = own.substr(0, own.find_first_of("\r\n \t"));
			if (own.compare(0, 8, "https://") == 0 || own.compare(0, 7, "http://") == 0)
				server = own;
			while (!server.empty() && server.back() == '/')
				server.pop_back();
			return server;
		}

		Code getMyCode()
		{
			prepare();
			return gHasKey ? getCode(gContacts.mKey) : 0;
		}

		std::vector<Contact> getContacts()
		{
			prepare();
			Locked lock;
			return gContacts.getAll();
		}

		Contacts::Result addContact(Code code)
		{
			prepare();
			Contacts::Result result;
			{
				Locked lock;
				result = gContacts.add(code);
			}
			saveContacts();
			return result;
		}

		void removeContact(Code code)
		{
			prepare();
			{
				Locked lock;
				gContacts.remove(code);
			}
			saveContacts();
		}

		bool isThere(uint64_t id)
		{
			prepare();
			Locked lock;
			for (const Presence& presence : gPresences)
			{
				if (presence.mId == id && id != 0)
					return (friends::getTime() < presence.mTime + THERE_TIME);
			}
			return false;
		}

		void update(bool wanted)
		{
			if (!wanted)
			{
				if (gWanted)
				{
					gWanted = false;
					gProgress.mCancel = true;
				}
				gState = State::OFF;
				return;
			}
			if (gExit)
				return;
			prepare();
			saveContacts();
			if (gServer.empty() || !gHasKey)
			{
				gState = State::NO_SERVER;
				return;
			}
			if (!gWanted)
			{
				if (gUsingNetwork)		// Still ending the last time
					return;
				Sockets::startupSockets();
				if (!Sockets::isInitialized())
				{
					setProblem("The 3DS didn't start its Internet connection. Is wireless communication turned on?");
					gState = State::FAILED;
					return;
				}
				gState = State::CONNECTING;
				gWanted = true;
			}
			if (!gThreadRunning)
			{
				gThreadRunning = true;
				s32 mainPriority = 0x30;
				svcGetThreadPriority(&mainPriority, CUR_THREAD_HANDLE);
				const s32 priority = std::min<s32>(mainPriority + 2, 0x3f);
				Thread thread = nullptr;
				for (const int core : { 2, 1, -2 })		// The New 3DS's extra core for the encryption, if possible
				{
					if (nullptr == thread)
						thread = threadCreate(threadFunc, nullptr, 0x10000, priority, core, true);
				}
				if (nullptr == thread)
				{
					gThreadRunning = false;
					gExit = true;
					gState = State::FAILED;
				}
			}
		}

		bool isUsingNetwork()
		{
			return gUsingNetwork;
		}

		State getState()
		{
			return gState;
		}

		std::string getStatus()
		{
			switch (gState.load())
			{
				case State::NO_SERVER:	 return gHasKey ? "There's no server for the online mode yet." : "The 3DS couldn't make a friend code.";
				case State::CONNECTING:	 return "Connecting...";
				case State::CONNECTED:	 return "You're online!";
				case State::FAILED:
				{
					Locked lock;
					return gProblem.empty() ? "No connection right now." : gProblem;
				}
				default:				 return "The online mode is off.";
			}
		}

		void interrupt()
		{
			gWanted = false;		// The next "update" starts it again
			gProgress.mCancel = true;
			for (int k = 0; k < 600 && gUsingNetwork; ++k)		// Up to 3 seconds
				svcSleepThread(5 * 1000 * 1000);
		}

		void retry()
		{
			gRetry = true;
		}

		void requestStop()
		{
			gExit = true;
			gProgress.mCancel = true;
		}

		void stop()
		{
			requestStop();
			for (int k = 0; k < 1000 && gThreadRunning; ++k)		// Up to 5 seconds
				svcSleepThread(5 * 1000 * 1000);
			if (gPrepared)
				saveContacts();
		}

	#endif
	}
}

#endif
