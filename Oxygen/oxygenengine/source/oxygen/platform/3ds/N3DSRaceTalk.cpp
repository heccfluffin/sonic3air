/*
*	Part of the Oxygen Engine / Sonic 3 A.I.R. software distribution.
*	Nintendo 3DS port: agreeing on a race with a friend nearby (see header)
*
*	Published under the GNU GPLv3 open source software license, see license.txt
*	or https://www.gnu.org/licenses/gpl-3.0.en.html
*/

#include "oxygen/pch.h"

#if defined(PLATFORM_3DS)

#include "oxygen/platform/3ds/N3DSRaceTalk.h"


namespace n3ds
{
	namespace racetalk
	{
		bool Talk::invite(uint64_t to, uint8_t act, uint32_t number, uint64_t now)
		{
			if (mState != State::IDLE || to == 0)
				return false;
			mPartner = to;
			mAct = act;
			mNumber = (number == 0) ? 1 : number;
			change(State::INVITING, now);
			return true;
		}

		bool Talk::accept(uint64_t now)
		{
			if (mState != State::INVITED)
				return false;
			mAnswered = mNumber;
			change(State::JOINING, now);
			return true;
		}

		void Talk::decline(uint64_t now)
		{
			if (mState != State::INVITED)
				return;
			mAnswered = mNumber;
			mLastSign.mPhase = Sign::Phase::DECLINE;
			mLastSign.mAct = mAct;
			mLastSign.mNumber = mNumber;
			mLastSign.mTo = mPartner;
			mLastSignUntil = now + INVITE_TIME;
			change(State::IDLE, now);
		}

		void Talk::cancel(uint64_t now)
		{
			if (mState == State::INVITED)
				decline(now);
			change(State::IDLE, now);
		}

		void Talk::onSign(uint64_t myId, uint64_t from, const Sign& sign, uint64_t now)
		{
			const bool toMe = (sign.mTo == myId && sign.mNumber != 0);
			const bool same = toMe && (sign.mNumber == mNumber);
			const bool invites = toMe && (sign.mPhase == Sign::Phase::INVITE) && (sign.mNumber != mAnswered);
			if (mState != State::IDLE && from != mPartner)
				return;

			switch (mState)
			{
				case State::IDLE:
				{
					if (invites)
					{
						mPartner = from;
						mAct = sign.mAct;
						mNumber = sign.mNumber;
						mNews = News::INVITED;
						change(State::INVITED, now);
					}
					break;
				}

				case State::INVITING:
				{
					if (same && sign.mPhase == Sign::Phase::ACCEPT)
					{
						change(State::READY_TO_HOST, now);
					}
					else if (same && sign.mPhase == Sign::Phase::DECLINE)
					{
						mNews = News::DECLINED;
						change(State::IDLE, now);
					}
					else if (invites && from < myId)
					{
						// Both had the same idea at the same time: that's a yes, and the lower ID's invitation counts
						mAct = sign.mAct;
						mNumber = mAnswered = sign.mNumber;
						change(State::JOINING, now);
					}
					break;
				}

				case State::INVITED:
				{
					if (same && sign.mPhase == Sign::Phase::INVITE)
					{
						mSince = now;		// Still wants to
					}
					else if (invites)
					{
						mAct = sign.mAct;	// Changed their mind about the act
						mNumber = sign.mNumber;
						change(State::INVITED, now);
					}
					else
					{
						mNews = News::CANCELLED;
						change(State::IDLE, now);
					}
					break;
				}

				case State::JOINING:
				{
					if (same && sign.mPhase == Sign::Phase::HOST)
					{
						change(State::READY_TO_JOIN, now);
					}
					else if (!same)
					{
						mNews = News::CANCELLED;
						change(State::IDLE, now);
					}
					break;
				}

				default:
					break;
			}
		}

		void Talk::update(uint64_t now)
		{
			if (getSecondsLeft(now) > 0)
				return;
			if (mState == State::INVITING || mState == State::INVITED || mState == State::JOINING)
			{
				mNews = (mState == State::INVITING) ? News::NO_ANSWER : (mState == State::INVITED) ? News::CANCELLED : News::LOST;
				change(State::IDLE, now);
			}
		}

		Sign Talk::getSign(uint64_t now) const
		{
			Sign sign;
			if (mState == State::INVITING || mState == State::READY_TO_HOST || mState == State::JOINING || mState == State::READY_TO_JOIN)
			{
				sign.mPhase = (mState == State::INVITING || mState == State::READY_TO_HOST) ? Sign::Phase::INVITE : Sign::Phase::ACCEPT;
				sign.mAct = mAct;
				sign.mNumber = mNumber;
				sign.mTo = mPartner;
			}
			else if (now < mLastSignUntil)
			{
				sign = mLastSign;
			}
			return sign;
		}

		int Talk::getSecondsLeft(uint64_t now) const
		{
			const uint64_t end = mSince + ((mState == State::JOINING) ? JOIN_TIME : INVITE_TIME);
			return (now >= end) ? 0 : (int)((end - now + 999) / 1000);
		}

		News Talk::takeNews()
		{
			const News news = mNews;
			mNews = News::NONE;
			return news;
		}

		bool Talk::takeStart(bool& outIsHost, uint64_t now)
		{
			if (mState != State::READY_TO_HOST && mState != State::READY_TO_JOIN)
				return false;
			outIsHost = (mState == State::READY_TO_HOST);
			// Notes can still go out for a moment: they shouldn't look as if this was cancelled
			mLastSign = getSign(now);
			mLastSignUntil = now + 10 * 1000;
			change(State::IDLE, now);
			return true;
		}
	}
}

#endif
