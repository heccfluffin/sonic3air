/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: the Sonic Gear's online mode, for friends who aren't nearby. The same notes as by local wireless (see
*	N3DSFriends) go through a small server, which only hands them over if both players have entered each other's friend code.
*	The server and how to run one: sonic3air/build/_3ds/online.
*
*	The friend code is calculated from a random key that never leaves this console, except for the server, which has to check it.
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#pragma once

#if defined(PLATFORM_3DS)

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>


namespace n3ds
{
	namespace online
	{
		typedef std::array<uint8_t, 16> Key;
		typedef uint64_t Code;					// 55 bits, 0 for none

		// ----- Codes -----

		static const size_t CODE_LENGTH = 12;		// Letters and digits to enter, the last one finds typos
		Code getCode(const Key& key);
		std::string formatCode(Code code);			// "ABCD-EFGH-JKMN"
		Code parseCode(const std::string& text);	// Anything between the letters is ignored; 0 if it can't be one
		int getLetterValue(char letter);			// 0 to 31, or -1. O counts as 0, and I and L as 1
		char getLetter(int value);

		// ----- What's exchanged with the server, see online/src/worker.js -----

		static const size_t MAX_CONTACTS = 8;		// As many as the list of friends has
		static const size_t MAX_ANSWER_SIZE = 4096;
		struct Letter
		{
			Code mFrom = 0;
			std::vector<uint8_t> mNote;
		};
		std::vector<uint8_t> makeRequest(const Key& key, const std::vector<Code>& contacts, const std::vector<uint8_t>& note);
		bool readAnswer(const std::string& answer, int& outPause, std::vector<Letter>& outLetters);		// The pause in seconds

		// ----- Contacts -----

		struct Contact
		{
			Code mCode = 0;
			uint64_t mId = 0;			// As in their notes, 0 until they were there for the first time
			std::string mName;			// The same
		};

		class Contacts
		{
		public:
			enum class Result { ADDED, OWN_CODE, KNOWN, FULL };
			Result add(Code code);
			bool remove(Code code);
			bool onNote(Code from, uint64_t id, const std::string& name);		// False if it isn't from a contact, or pretends to be another one
			const std::vector<Contact>& getAll() const	{ return mContacts; }
			std::vector<Code> getCodes() const;

			std::string save() const;
			bool load(const std::string& text);		// False if there's no key in it

			Key mKey = { { 0 } };
			bool mHasChanged = false;

		private:
			std::vector<Contact> mContacts;
		};

		// ----- For this console -----

		enum class State
		{
			OFF,
			NO_SERVER,			// This build doesn't know any
			CONNECTING,
			CONNECTED,
			FAILED
		};

		Code getMyCode();						// 0 if there's none, because the console didn't make random numbers
		std::string getServerAddress();			// Also for the bug reports (see N3DSBugReport)
		std::vector<Contact> getContacts();
		Contacts::Result addContact(Code code);
		void removeContact(Code code);
		bool isThere(uint64_t id);				// From the server, right now

		// Called every frame. "wanted" while the online mode is on and nothing else needs the wireless. Opens the sockets when needed
		void update(bool wanted);
		bool isUsingNetwork();					// The sockets have to stay open that long
		State getState();
		std::string getStatus();				// For the player to read
		void interrupt();						// Waits until it lets go of the network, for whoever wants to close the sockets
		void retry();							// Right away, instead of waiting for the next time
		void requestStop();						// When the game exits
		void stop();
	}
}

#endif
