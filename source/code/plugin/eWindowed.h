#pragma once

namespace eWindowed
{
	// Forces Manhunt 2 into a normal, resizable desktop window by intercepting
	// the Direct3D 9 device creation. Call before the game creates its device.
	void Init();
}
