// 같은 계산 안의 중복 조회를 줄이되 다음 계산의 장애물 변경은 즉시 반영한다.
component->Restore();
component->_fadeEnabled = 0;
component->_highViewEnabled = 0;
component->_avoidEnabled = 0;
wall->SetActorLocation(focus + FVector(10000, 0, 0));
auto const beforeQueries = component->GetTraceQueryCount();
auto const clearCamera = solve(0);
auto const clearQueries = component->GetTraceQueryCount() - beforeQueries;
record(clearCamera.Equals(camera, .1), TEXT("비용 절감 유지 후 장애물 없는 원래 구도 보존"));
record(clearQueries <= 14 && clearQueries > 0, TEXT("같은 조건의 충돌 경로를 재사용해 빈 공간 조회 중복 제거"));
wall->SetActorLocation(focus + FVector(100, 0, 20));
auto const blockedAgain = solve(.1F);
record(!blockedAgain.Equals(camera, 1), TEXT("캐시가 다음 계산의 장애물 변경을 가리지 않음"));
wall->SetActorLocation(focus + FVector(10000, 0, 0));
component->Restore();
