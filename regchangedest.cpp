#include "regaddr_action.h"

int main (int argc, char * argv[])
{
	return i2pd_tools::GenerateAddressBookUpdate (
		argc, argv,
		i2pd_tools::AddressBookAction::ChangeDestination);
}
