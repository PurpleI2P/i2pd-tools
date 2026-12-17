#ifndef I2PD_TOOLS_REGADDR_ACTION_H
#define I2PD_TOOLS_REGADDR_ACTION_H

namespace i2pd_tools
{
	enum class AddressBookAction
	{
		AddDestination,
		ChangeDestination
	};

	int GenerateAddressBookUpdate (
		int argc, char * argv[], AddressBookAction action);
}

#endif // I2PD_TOOLS_REGADDR_ACTION_H
