#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "Base.h"
#include "Identity.h"
#include "regaddr_action.h"

namespace
{
	class CryptoGuard
	{
	public:
		CryptoGuard ()
		{
			i2p::crypto::InitCrypto (false);
		}

		~CryptoGuard ()
		{
			i2p::crypto::TerminateCrypto ();
		}

		CryptoGuard (const CryptoGuard&) = delete;
		CryptoGuard& operator= (const CryptoGuard&) = delete;
	};

	bool LoadPrivateKeys (
		const char * filename,
		i2p::data::PrivateKeys& keys)
	{
		std::ifstream input (filename, std::ios::binary);

		if (!input)
		{
			std::cerr << "Can't open keyfile "
				<< filename << std::endl;
			return false;
		}

		const std::istreambuf_iterator<char> begin (input);
		const std::istreambuf_iterator<char> end;
		std::vector<uint8_t> buffer (begin, end);

		if (input.bad ())
		{
			std::cerr << "Failed to read keyfile "
				<< filename << std::endl;
			return false;
		}

		if (buffer.empty () ||
			!keys.FromBuffer (buffer.data (), buffer.size ()))
		{
			std::cerr << "Failed to load keyfile "
				<< filename << std::endl;
			return false;
		}

		return true;
	}

	const char * GetActionName (
		i2pd_tools::AddressBookAction action)
	{
		switch (action)
		{
			case i2pd_tools::AddressBookAction::AddDestination:
				return "adddest";

			case i2pd_tools::AddressBookAction::ChangeDestination:
				return "changedest";
		}

		return nullptr;
	}
}

namespace i2pd_tools
{
	int GenerateAddressBookUpdate (
		int argc,
		char * argv[],
		AddressBookAction action)
	{
		if (argc != 4)
		{
			std::cerr << "Usage: " << argv[0]
				<< " oldfilename newfilename address"
				<< std::endl;
			return 1;
		}

		const char * actionName = GetActionName (action);

		if (!actionName)
		{
			std::cerr << "Invalid address-book action"
				<< std::endl;
			return 1;
		}

		CryptoGuard crypto;

		i2p::data::PrivateKeys oldKeys, newKeys;

		if (!LoadPrivateKeys (argv[1], oldKeys) ||
			!LoadPrivateKeys (argv[2], newKeys))
			return 1;

		const auto oldPublic = oldKeys.GetPublic ();
		const auto newPublic = newKeys.GetPublic ();

		if (!oldPublic || !newPublic)
		{
			std::cerr << "Failed to obtain public key from keyfile"
				<< std::endl;
			return 1;
		}

		if (oldPublic->ToBase64 () == newPublic->ToBase64 ())
		{
			std::cerr << "Old and new Destinations are identical"
				<< std::endl;
			return 1;
		}

		std::ostringstream output;

		// Construct the address-book record.
		output << argv[3] << '='
			<< newPublic->ToBase64 ()
			<< "#!action=" << actionName
			<< "#olddest=" << oldPublic->ToBase64 ();

		// Sign the record with the old Destination.
		std::string signedData = output.str ();

		const auto oldSignatureLen =
			oldPublic->GetSignatureLen ();

		std::vector<uint8_t> oldSignature (oldSignatureLen);

		oldKeys.Sign (
			reinterpret_cast<const uint8_t *> (signedData.data ()),
			static_cast<int> (signedData.size ()),
			oldSignature.data ());

		output << "#oldsig="
			<< i2p::data::ByteStreamToBase64 (
				oldSignature.data (), oldSignature.size ());

		// Sign the record, including oldsig, with the new Destination.
		signedData = output.str ();

		const auto signatureLen =
			newPublic->GetSignatureLen ();

		std::vector<uint8_t> signature (signatureLen);

		newKeys.Sign (
			reinterpret_cast<const uint8_t *> (signedData.data ()),
			static_cast<int> (signedData.size ()),
			signature.data ());

		output << "#sig="
			<< i2p::data::ByteStreamToBase64 (
				signature.data (), signature.size ());

		std::cout << output.str () << std::endl;

		return 0;
	}
}
