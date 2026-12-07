#include "DelayedFileOpenSupport.h"
//
#include <utility>

namespace DorelLogger
{

bool DelayedFileOpenSupport::PrepareDelayedFileOpen(FileIsOpenFunction aFileIsOpenFcn,
                                                    OpenFileFunction   aOpenFileFcn)
{
  if (mDelayOpenParams || !aFileIsOpenFcn || !aOpenFileFcn)
    return false;

  if (aFileIsOpenFcn())
    return false;

  mDelayOpenParams =
    std::make_unique<DelayOpenParams>(std::move(aFileIsOpenFcn), std::move(aOpenFileFcn));

  return true;
}

bool DelayedFileOpenSupport::OpenFileDelayed()
{
  if (!mDelayOpenParams)
    return false;

  // drop the registration before the attempt, so it is dropped whatever the outcome
  auto params = std::move(mDelayOpenParams);

  auto & [fileIsOpen, openFile] = *params;

  if (fileIsOpen())
    return true;

  try
  {
    return openFile();
  }
  catch (...)
  {
    return false;
  }
}

}  // namespace DorelLogger
